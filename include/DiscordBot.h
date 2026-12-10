#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include <random>
#include <atomic>

struct EmbedField {
    std::string name;
    std::string value;
    bool inlineField = true;
};

struct Embed {
    std::string title;
    std::string description;
    int color = 0x5865F2;          // blurple por defecto
    std::vector<EmbedField> fields;
    std::string footer;
    std::string timestamp;         // ISO-8601 UTC
};

class DiscordBot {
private:
    std::string botToken;
    std::string channelId;
    std::vector<std::string> userAgents;
    std::mt19937 gen;
    std::atomic<bool> running;

public:
    DiscordBot();
    DiscordBot(const std::string& token, const std::string& channel);
    ~DiscordBot();

    bool SendEmbed(const Embed& embed);
    void SetToken(const std::string& token);
    void SetChannel(const std::string& channel);

private:
    bool SendSingleEmbed(const Embed& embed);
    std::string CreateEmbedJson(const Embed& embed);
    std::string GetRandomUserAgent();
};
