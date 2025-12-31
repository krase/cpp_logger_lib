#include "../include/library.h"


#include <condition_variable>
#include <functional>
#include <iostream>
#include <string>
#include <utility>


static Logger logger;

Logger::Logger()
{
    m_renderThread = std::thread([&]() { renderThread(); });
    m_renderFunc = [](const LogItem& item){ stdoutLogger(item); };
}

Logger::~Logger()
{
    stop();
}

void Logger::stdoutLogger(const LogItem& item)
{
    switch (item.level)
    {
    case LogLevel::DEBUG:
        {
            std::cout << "🛠️ ";
            //std::cout << "\033[94m[D]\033[0m ";
        } break;
    case LogLevel::INFO:
        {
            std::cout << "⚠️ ";
            //std::cout << "\033[33m[I]\033[0m ";
        } break;
    case LogLevel::ERROR:
        {
            std::cout << "🚨 ";
            //std::cout << "\033[31m[E]\033[0m ";
        } break;
    default:
        return;
    }
    std::cout << item.message << "  " << item.file << ":" << item.line << std::endl;
}

void Logger::log(const LogLevel level, const char* file, const size_t line, const std::string& message)
{
    {
        std::lock_guard lock(m_queueMutex);
        m_queue.push({level, file, line, std::forward<const std::string>(message)});
    }
    m_queueCondition.notify_one();
}

void Logger::stop()
{
    m_running = true;
    if (!m_running.exchange(false))
        return;

    m_queueCondition.notify_all();
    if (m_renderThread.joinable())
        m_renderThread.join();
}

void Logger::renderThread()
{
    std::unique_lock<std::mutex> lock(m_queueMutex);
    while (m_running)
    {
        m_queueCondition.wait(lock, [this]
        {
            return !m_queue.empty() || !m_running;
        });

        if (!m_renderFunc)
            continue;
        if (m_queue.empty())
            continue;

        while (!m_queue.empty())
        {
            const auto item = m_queue.front();
            m_queue.pop();

            lock.unlock();
            m_renderFunc(item);
            lock.lock();
        }

        lock.unlock();
    }
}

// ---- public interface ----

void logImpl(const LogLevel level, const char* file, const size_t line, const std::string&& text)
{
    logger.log(level, file, line, std::forward<const std::string>(text));
}




