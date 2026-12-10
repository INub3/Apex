#pragma once
#include <windows.h>
#include <string>
#include <queue>
#include <vector>
#include <mutex>
#include <atomic>
#include <functional>

class KeyLogger {
private:
    HHOOK keyboardHook;
    std::string buffer;
    std::queue<std::string> messageQueue;
    mutable std::mutex queueMutex;
    std::atomic<size_t> totalKeys;
    std::function<void(const std::string&)> onMessageCallback;

public:
    KeyLogger();
    ~KeyLogger();

    bool Initialize();
    void SetCallback(std::function<void(const std::string&)> callback);
    std::string GetNextMessage();
    std::string PeekNextMessage();
    std::vector<std::string> PeekMessages(size_t max);
    void PopMessage();
    void PopMessages(size_t count);
    size_t GetTotalKeys() const;
    void ClearBuffer();

private:
    static LRESULT CALLBACK KeyboardProcStatic(int nCode, WPARAM wParam, LPARAM lParam);
    LRESULT KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
    void ProcessKey(DWORD vkCode);
    std::string VkCodeToString(DWORD vkCode);
};