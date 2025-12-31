
#pragma once

#include <sstream>
#include <string>
#include <queue>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <stdexcept>

enum class LogLevel
{
    DEBUG,
    INFO,
    ERROR,
    NUM_LOG_LEVELS,
};

class LogItem
{
public:
    LogItem() = default;
    ~LogItem() = default;

    LogLevel level = LogLevel::DEBUG;
    std::string file;
    size_t line = 0;
    std::string message;
};

using LogRenderer = std::function<void(const LogItem&)>;

class Logger
{
public:

    Logger();

    ~Logger();

    static void stdoutLogger(const LogItem& item);

    void log(LogLevel level, const char* file, size_t line, const std::string& message);

    void setRenderer(LogRenderer renderFunc)
    {
        m_renderFunc = std::move(renderFunc);
    }

    void stop();

private:

    void renderThread();

    //std::deque<LogItem> m_queue;
    std::queue<LogItem> m_queue;
    LogRenderer m_renderFunc;

    std::thread m_renderThread;
    std::atomic<bool> m_running = true;
    std::condition_variable m_queueCondition{};
    std::mutex m_queueMutex{};
};

// ---- helper to convert anything streamable to string ----
template<typename T>
std::string toString(const T& value)
{
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

// ---- base case: no args left ----
inline void formatToStream(std::ostringstream& oss,
                           const std::string& fmt,
                           const std::size_t pos)
{
    // append remaining literal text
    oss << fmt.substr(pos);
}

// ---- recursive formatter ----
template<typename T, typename... Rest>
void formatToStream(std::ostringstream& oss,
                    const std::string& fmt,
                    const std::size_t pos,
                    T&& value,
                    Rest&&... rest)
{
    const auto open = fmt.find('{', pos);
    const auto close = fmt.find('}', open == std::string::npos ? pos : open + 1);

    if (open == std::string::npos || close == std::string::npos)
        throw std::runtime_error("Not enough placeholders for arguments");

    // append literal text before placeholder
    oss << fmt.substr(pos, open - pos);

    // insert argument
    oss << toString(std::forward<T>(value));

    // continue after '}'
    formatToStream(oss, fmt, close + 1, std::forward<Rest>(rest)...);
}


void logImpl(LogLevel level, const char *file, size_t line, const std::string&& text);

template<typename... Args>
void logWithVarArgs(const LogLevel level, const char* file, const size_t line, const std::string& fmt, Args&&... args) noexcept
{
    std::ostringstream oss;
    formatToStream(oss, fmt, 0, std::forward<Args>(args)...);

    logImpl(level, file, line, oss.str());
}


// ---- MacroDefinitions ----

#define LOG_DEBUG(fmt, ...) logWithVarArgs(LogLevel::DEBUG, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)  logWithVarArgs(LogLevel::INFO,  __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...) logWithVarArgs(LogLevel::ERROR, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

#define LOG_DEBUG_STREAM(expr)                              \
do {                                                        \
    std::ostringstream _log_ss_;                            \
    _log_ss_ << expr;                                       \
    logWithVarArgs(LogLevel::DEBUG, __FILE__, __LINE__, _log_ss_.str()); \
} while(false)

#define LOG_INFO_STREAM(expr)                               \
do {                                                        \
    std::ostringstream _log_ss_;                            \
    _log_ss_ << expr;                                       \
    logWithVarArgs(LogLevel::INFO, __FILE__, __LINE__, _log_ss_.str()); \
} while(false)

#define LOG_ERROR_STREAM(expr)                              \
do {                                                        \
    std::ostringstream _log_ss_;                            \
    _log_ss_ << expr;                                       \
    logWithVarArgs(LogLevel::ERROR, __FILE__, __LINE__, _log_ss_.str()); \
} while(false)
