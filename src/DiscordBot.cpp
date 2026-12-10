#include "DiscordBot.h"
#include <winhttp.h>
#include <sstream>
#include <cstdlib>
#include <cstdio>
#include <cstring>

namespace {

// Limites de Discord para no recibir un 400 por exceso de longitud.
constexpr size_t kMaxTitle = 256;
constexpr size_t kMaxDescription = 4096;
constexpr size_t kMaxFieldName = 256;
constexpr size_t kMaxFieldValue = 1024;
constexpr size_t kMaxFooter = 2048;
constexpr size_t kMaxFields = 25;

std::string Truncate(const std::string& value, size_t maxBytes) {
    if (value.size() <= maxBytes) {
        return value;
    }
    // Retroceder hasta un limite de caracter UTF-8 valido.
    size_t cut = maxBytes;
    while (cut > 0 && (static_cast<unsigned char>(value[cut]) & 0xC0) == 0x80) {
        --cut;
    }
    return value.substr(0, cut);
}

std::string EscapeJson(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 16);
    for (char c : input) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (static_cast<unsigned char>(c) < 0x20) {
                char buf[7];
                sprintf_s(buf, "\\u%04x", static_cast<unsigned char>(c));
                out += buf;
            }
            else {
                out += c;
            }
            break;
        }
    }
    return out;
}

struct HttpResult {
    bool ok = false;
    DWORD status = 0;
    DWORD retryAfterMs = 0;
};

std::wstring Widen(const std::string& value) {
    return std::wstring(value.begin(), value.end());
}

// Un solo intento. Devuelve estado HTTP y, si hay 429, el Retry-After.
HttpResult PostOnce(const std::string& token, const std::string& channel,
                    const std::string& userAgent, const std::string& payload) {
    HttpResult result;

    HINTERNET hSession = WinHttpOpen(Widen(userAgent).c_str(),
                                     WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                     WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) {
        return result;
    }
    WinHttpSetTimeouts(hSession, 5000, 5000, 10000, 10000);

    HINTERNET hConnect = WinHttpConnect(hSession, L"discord.com",
                                        INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        return result;
    }

    const std::wstring endpoint = L"/api/v10/channels/" + Widen(channel) + L"/messages";
    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", endpoint.c_str(), NULL,
                                            WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                            WINHTTP_FLAG_SECURE);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return result;
    }

    const std::wstring headers = L"Authorization: Bot " + Widen(token) + L"\r\n" +
                                 L"Content-Type: application/json\r\n" +
                                 L"User-Agent: " + Widen(userAgent);

    const BOOL sent = WinHttpSendRequest(hRequest, headers.c_str(),
                                         static_cast<DWORD>(headers.length()),
                                         const_cast<char*>(payload.data()),
                                         static_cast<DWORD>(payload.length()),
                                         static_cast<DWORD>(payload.length()), 0);

    if (sent && WinHttpReceiveResponse(hRequest, NULL)) {
        DWORD status = 0;
        DWORD size = sizeof(status);
        WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                            NULL, &status, &size, NULL);
        result.status = status;
        result.ok = (status == 200 || status == 201);

        if (status == 429) {
            wchar_t retry[64] = {0};
            DWORD retrySize = sizeof(retry);
            if (WinHttpQueryHeaders(hRequest, WINHTTP_QUERY_CUSTOM, L"Retry-After",
                                    retry, &retrySize, NULL)) {
                result.retryAfterMs = static_cast<DWORD>(_wtoi(retry)) * 1000u + 500u;
            }
        }
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return result;
}

} // namespace

DiscordBot::DiscordBot()
    : DiscordBot("", "") {}

DiscordBot::DiscordBot(const std::string& token, const std::string& channel)
    : gen(std::random_device{}()), running(true) {
    botToken = token;
    channelId = channel;

    userAgents = {
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36",
        "DiscordBot/1.0 (+https://discord.com)",
        "Mozilla/5.0 (compatible; DiscordBot/1.0; +http://example.com)",
        "API Client/2.0",
        "CustomBot/3.1"
    };
}

DiscordBot::~DiscordBot() {
    running = false;
}

void DiscordBot::SetToken(const std::string& token) {
    botToken = token;
}

void DiscordBot::SetChannel(const std::string& channel) {
    channelId = channel;
}

std::string DiscordBot::CreateEmbedJson(const Embed& embed) {
    std::stringstream json;
    json << "{\"embeds\":[{";

    bool needsComma = false;
    if (!embed.title.empty()) {
        json << "\"title\":\"" << EscapeJson(Truncate(embed.title, kMaxTitle)) << "\"";
        needsComma = true;
    }
    if (!embed.description.empty()) {
        if (needsComma) json << ",";
        json << "\"description\":\""
             << EscapeJson(Truncate(embed.description, kMaxDescription)) << "\"";
        needsComma = true;
    }
    if (needsComma) json << ",";
    json << "\"color\":" << embed.color;
    needsComma = true;

    if (!embed.fields.empty()) {
        json << ",\"fields\":[";
        const size_t count = embed.fields.size() < kMaxFields ? embed.fields.size() : kMaxFields;
        for (size_t i = 0; i < count; ++i) {
            const EmbedField& field = embed.fields[i];
            if (i) json << ",";
            json << "{\"name\":\"" << EscapeJson(Truncate(field.name, kMaxFieldName)) << "\","
                 << "\"value\":\"" << EscapeJson(Truncate(field.value, kMaxFieldValue)) << "\","
                 << "\"inline\":" << (field.inlineField ? "true" : "false") << "}";
        }
        json << "]";
    }

    if (!embed.footer.empty()) {
        json << ",\"footer\":{\"text\":\"" << EscapeJson(Truncate(embed.footer, kMaxFooter)) << "\"}";
    }
    if (!embed.timestamp.empty()) {
        json << ",\"timestamp\":\"" << EscapeJson(embed.timestamp) << "\"";
    }

    json << "}]}";
    return json.str();
}

bool DiscordBot::SendEmbed(const Embed& embed) {
    if (botToken.empty() || channelId.empty()) {
        return false;
    }
    return SendSingleEmbed(embed);
}

bool DiscordBot::SendSingleEmbed(const Embed& embed) {
    const std::string userAgent = GetRandomUserAgent();
    const std::string payload = CreateEmbedJson(embed);

    for (int attempt = 0; attempt < 4; ++attempt) {
        const HttpResult result = PostOnce(botToken, channelId, userAgent, payload);
        if (result.ok) {
            return true;
        }
        if (result.status == 429) {
            Sleep(result.retryAfterMs ? result.retryAfterMs : 3000);
            continue;
        }
        if (result.status == 0 || result.status >= 500) {
            Sleep(1000u * static_cast<DWORD>(attempt + 1));
            continue;
        }
        return false;   // 401/403/404: token o canal invalidos
    }

    return false;
}

std::string DiscordBot::GetRandomUserAgent() {
    std::uniform_int_distribution<> dist(0, static_cast<int>(userAgents.size()) - 1);
    return userAgents[dist(gen)];
}
