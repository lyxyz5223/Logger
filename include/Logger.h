#pragma once
#ifndef LOGGER_H
#define LOGGER_H


#include <string>
#include <memory>
#include <functional>
#include <iostream>
#include <any>

// 用于支持 << 流式传递打印日志
// LoggerStream.h
#include <sstream>
#include <cstdint>

#include <type_traits>
#include <utility>
#include <chrono>
#include <string_view>

#ifdef _WIN32
    #ifdef  LYXYZ5223_LOGGER_EXPORTS
        #define LYXYZ5223_LOGGER_API __declspec(dllexport)
    #else
        #define LYXYZ5223_LOGGER_API __declspec(dllimport)
    #endif
#else
    #define LYXYZ5223_LOGGER_API __attribute__((visiability("default")))
#endif
#if !defined(LYXYZ5223_LOGGER_EXPORTS) && !defined(USE_STD_FORMAT)
    #ifndef FMT_HEADER_ONLY
        #define FMT_HEADER_ONLY
    #endif
#include "fmt/format.h" // 完整功能
#endif

// C++ 标准库版本判断
#if __cplusplus >= 202002L && defined(USE_STD_FORMAT)
// C++20 或更高版本
#include <format>
namespace LoggerFormatNS = std;
#else

#include "fmt/core.h"   // 仅基础格式化

namespace LoggerFormatNS = fmt;
#endif

// 日志打印等级
enum class LogLevel : int
{
    trace = 0,
    debug,
    info,
    warning,
    error,
    critical,
    off
};
// 日志打印的颜色模式（如黑白或彩色）
enum class LogColorMode : int
{
    automatic,
    always,
    never
};

class LoggerInterface; // 前置声明
class Logger;
class LoggerSinkInterface;

// 辅助类：流式日志打印
class LoggerStream
{
public:
    LoggerStream(LoggerInterface *logger, std::function<void(const std::string &)> log_func)
        : logger(logger), logFunc(log_func) {}

    // 允许移动
    LoggerStream(LoggerStream &&) noexcept = default;
    LoggerStream &operator=(LoggerStream &&) noexcept = default;

    // 禁止拷贝
    LoggerStream(const LoggerStream &) = delete;
    LoggerStream &operator=(const LoggerStream &) = delete;

    template <typename T>
    LoggerStream &operator<<(const T &value)
    {
        ss << value;
        return *this;
    }

    ~LoggerStream()
    {
        logFunc(ss.str());
    }

private:
    LoggerInterface *logger;
    std::function<void(const std::string &)> logFunc;
    std::stringstream ss;
};


class LoggerDefaultFormatter
{
public:
    template <typename... Args>
    static std::string format(LoggerFormatNS::format_string<Args...> fmt, Args &&...args) noexcept
    {
        std::string fmsg = LoggerFormatNS::format(fmt, std::forward<Args>(args)...);
        return fmsg;
    }
};


template <typename T, class Fmt, class... Args>
using FormatFunctionCallT = decltype(T::format(std::declval<const Fmt&>(), std::declval<Args>()...));
template <typename, class, class = void, class...>
struct HasFormatStatic : std::false_type {};
template <typename T, class Fmt, class... Args>
struct HasFormatStatic<T, Fmt, std::void_t<FormatFunctionCallT<T, Fmt, Args...>>, Args...> : std::true_type {};
template <typename T, class Fmt, class... Args>
inline constexpr bool HasFormatStaticV = HasFormatStatic<T, Fmt, Args...>::value;

struct LogSourceLocation
{
    const char *fileName = nullptr;
    long long line = 0;
    const char *functionName = nullptr;

    constexpr LogSourceLocation() = default;
    constexpr LogSourceLocation(const char *fileName, long long line, const char *functionName)
        : fileName(fileName), line(line), functionName(functionName) {}

    constexpr bool isEmpty() const noexcept {
        return line <= 0;
    }
};
using LogClock = std::chrono::system_clock;
using LogClockTimePoint = std::chrono::system_clock::time_point;
struct LogMsg
{
    LogMsg() = default;
    LogMsg(LogClockTimePoint logTime, LogSourceLocation sourLoc, size_t threadId, std::string_view loggerName, LogLevel level, std::string_view msg)
        : loggerName(loggerName),
          level(level),
          time(logTime),
          threadId(threadId),
          sourceLocation(sourLoc),
          payload(msg) {}
    LogMsg(const LogMsg &other) = default;
    LogMsg &operator=(const LogMsg &other) = default;

    std::string_view loggerName;
    LogLevel level{ LogLevel::off };
    LogClockTimePoint time;
    size_t threadId{ 0 };
    LogSourceLocation sourceLocation;
    std::string_view payload;

    mutable size_t colorRangeStart{0};
    mutable size_t colorRangeEnd{0};

    std::any userData; // for user implement
};

// 日志打印器接口
class LoggerInterface
{
public:
    virtual ~LoggerInterface() = default;
    virtual bool addSink(std::shared_ptr<LoggerSinkInterface> sink) = 0;
    virtual bool removeSink(std::shared_ptr<LoggerSinkInterface> sink) = 0;
    virtual void setLevel(LogLevel level) noexcept(false) = 0;
    virtual void setGlobalLevel(LogLevel level) noexcept(false) = 0;
    virtual void flush() noexcept = 0;
    virtual LogLevel level() const noexcept = 0;
    virtual LoggerStream trace() noexcept = 0;
    virtual LoggerStream debug() noexcept = 0;
    virtual LoggerStream info() noexcept = 0;
    virtual LoggerStream warning() noexcept = 0;
    virtual LoggerStream error() noexcept = 0;
    virtual LoggerStream critical() noexcept = 0;
    virtual void trace(const std::string &msg) noexcept = 0;
    virtual void debug(const std::string &msg) noexcept = 0;
    virtual void info(const std::string &msg) noexcept = 0;
    virtual void warning(const std::string &msg) noexcept = 0;
    virtual void error(const std::string &msg) noexcept = 0;
    virtual void critical(const std::string &msg) noexcept = 0;
};
using LoggerSinkPtr = std::shared_ptr<LoggerSinkInterface>;

// 错误码
typedef int LoggerErrorCodeType;
enum class LoggerErrorCode : LoggerErrorCodeType
{
    OK = 0,
    Unknown = 1,
    SinkNotInitialized = 2,
    PatternSetFailed = 3,
};

// 自定义日志抛出的错误
class LoggerException : public std::exception
{
private:
    std::string msg;
    LoggerErrorCode eCode;
public:
    explicit LoggerException(LoggerErrorCode code, const std::string& message) : msg(message), eCode(code) {}
    virtual char const* what() const noexcept override {
        return this->msg.c_str();
    }
    LoggerErrorCode code() const {
        return this->eCode;
    }
    std::string toString() const {
        return msg;
    }
    LoggerErrorCodeType toLoggerErrorCodeType() const {
        return static_cast<LoggerErrorCodeType>(eCode);
    }
    operator std::string() const {
        return msg;
    }
    operator LoggerErrorCode() const {
        return eCode;
    }
    operator LoggerErrorCodeType() const {
        return static_cast<LoggerErrorCodeType>(eCode);
    }
};

// 日志打印器
class Logger : public LoggerInterface
{
private:
    class LoggerImpl;
    std::unique_ptr<LoggerImpl> pImpl;
    friend class LoggerImpl;

    friend class LoggerSinkInterface;
    friend class ConsoleLoggerSink;
    friend class FileLoggerSink;

public:
    // 默认构造：仅使用ConsoleLoggerSink
    explicit Logger(const std::string &name);
    // 可以空sink的构造
    explicit Logger(const std::string &name, const std::vector<LoggerSinkPtr>& sinks);
    // 带有自定义 Sink 列表的构造函数
    // template <typename SinksIterator>
    // explicit Logger(const std::string &name, SinksIterator&& sinksBegin, SinksIterator&& sinksEnd);
    // explicit Logger(const std::string &name, std::vector<std::shared_ptr<LoggerSinkInterface>> sinks)
    //     : Logger(name, sinks.begin(), sinks.end()) {}
    ~Logger();
    // 添加 sink
    bool addSink(std::shared_ptr<LoggerSinkInterface> sink) override;
    // 移除 sink
    bool removeSink(std::shared_ptr<LoggerSinkInterface> sink) override;

    void setGlobalLevel(LogLevel level) noexcept(false) override;
    void setLevel(LogLevel level) noexcept(false) override;
    LogLevel level() const noexcept override;
    void flush() noexcept override;
    // 流式日志打印
    LoggerStream trace() noexcept override;
    LoggerStream debug() noexcept override;
    LoggerStream info() noexcept override;
    LoggerStream warning() noexcept override;
    LoggerStream error() noexcept override;
    LoggerStream critical() noexcept override;
    void trace(const std::string &msg) noexcept override;
    void debug(const std::string &msg) noexcept override;
    void info(const std::string &msg) noexcept override;
    void warning(const std::string &msg) noexcept override;
    void error(const std::string &msg) noexcept override;
    void critical(const std::string &msg) noexcept override;

    // fmt + args
    template <typename Formatter=LoggerDefaultFormatter, typename... Args>
    void trace(LoggerFormatNS::format_string<Args...> fmt, Args &&...args) noexcept {
        _loggerHelper<Formatter>(&LoggerInterface::trace, fmt, std::forward<Args>(args)...);
    }
    template <typename Formatter = LoggerDefaultFormatter, typename... Args>
    void debug(LoggerFormatNS::format_string<Args...> fmt, Args &&...args) noexcept {
        _loggerHelper<Formatter>(&LoggerInterface::debug, fmt, std::forward<Args>(args)...);
    }
    template <typename Formatter = LoggerDefaultFormatter, typename... Args>
    void info(LoggerFormatNS::format_string<Args...> fmt, Args &&...args) noexcept {
        _loggerHelper<Formatter>(&LoggerInterface::info, fmt, std::forward<Args>(args)...);
    }
    template <typename Formatter = LoggerDefaultFormatter, typename... Args>
    void warning(LoggerFormatNS::format_string<Args...> fmt, Args &&...args) noexcept {
        _loggerHelper<Formatter>(&LoggerInterface::warning, fmt, std::forward<Args>(args)...);
    }
    template <typename Formatter = LoggerDefaultFormatter, typename... Args>
    void error(LoggerFormatNS::format_string<Args...> fmt, Args &&...args) noexcept {
        _loggerHelper<Formatter>(&LoggerInterface::error, fmt, std::forward<Args>(args)...);
    }
    template <typename Formatter = LoggerDefaultFormatter, typename... Args>
    void critical(LoggerFormatNS::format_string<Args...> fmt, Args &&...args) noexcept {
        _loggerHelper<Formatter>(&LoggerInterface::critical, fmt, std::forward<Args>(args)...);
    }

private:
    template <typename Formatter = LoggerDefaultFormatter, typename... Args>
    void _loggerHelper(void (LoggerInterface::* func)(const std::string&), LoggerFormatNS::format_string<Args...> fmt, Args &&...args) noexcept {
        //static_assert(HasFormatStaticV<Formatter, FmtStr, Args...>,
        //    "Formatter must provide a static "
        //    "format(LoggerFormatNS::format_string<Args...>, Args&&...) overload"
        //    );
        std::string formattedMsg = Formatter::format(fmt, std::forward<Args>(args)...);
        // 处理后交给具体的日志实现
        (this->*func)(formattedMsg);
    }

};

class LoggerSinkInterface
{
protected:
    friend class Logger;
    friend class Logger::LoggerImpl;

protected:
    std::string m_pattern;
    LogLevel m_level;
    friend class Logger;
    // 用于内部获取实际sink的函数
    // virtual std::any getRealSink() = 0;

public:
    template <typename T>
    T *getSink()
    {
        return static_cast<T *>(this);
    }
    virtual ~LoggerSinkInterface() = default;
    virtual void flush() noexcept(false) = 0;
    virtual void setPattern(const std::string &pattern) = 0; // [%Y-%m-%d %H:%M:%S.%e] [%n] [%l] %v 输出 [2025-12-07 00:37:46.861] [VideoPlayer] [info] Got audio streams, current audio stream queue size: 258048
    virtual std::string pattern() const = 0;
    virtual void setLevel(LogLevel level) = 0;
    virtual LogLevel level() const = 0;
    virtual void log(const LogMsg &msg) = 0;
    virtual std::string getSinkName() const = 0;
};

// 预留了两种打印方法的 Sink 实现，要求每个日志系统都要实现这两种 Sink
// 也可以自定义更多 Sink 实现类
class ConsoleLoggerSink : public LoggerSinkInterface
{
protected:
    class Impl;
    std::unique_ptr<Impl> pImpl;
    friend class Impl;
    friend class Logger;
    friend class Logger::LoggerImpl;

#ifdef _WIN32
    typedef std::uint16_t LogColor;
#else
    typedef std::string_view LogColor;
#endif
    LogColor m_color;
    LogColorMode m_colorMode;

public:
    explicit ConsoleLoggerSink(LogColorMode colorMode = LogColorMode::automatic);
    ~ConsoleLoggerSink();
    virtual void flush() noexcept(false) override;
    virtual void setPattern(const std::string &pattern) override;
    virtual std::string pattern() const override;
    virtual void setLevel(LogLevel level) override;
    virtual LogLevel level() const override;
    virtual void log(const LogMsg &msg) override;

    void setColorMode(LogColorMode colorMode);
    void setColor(LogLevel level, LogColor colorCode);
    // LogColorMode getColorMode() const;
    // std::string_view getColor(LogLevel level) const;
    virtual std::string getSinkName() const
    {
        return "ConsoleLoggerSink";
    }
};

class FileLoggerSink : public LoggerSinkInterface
{
protected:
    class Impl;
    std::unique_ptr<Impl> pImpl;
    friend class Impl;
    friend class Logger;
    friend class Logger::LoggerImpl;

public:
    struct FileEventHandler
    {
        FileEventHandler() : beforeOpen(nullptr), afterOpen(nullptr), beforeClose(nullptr), afterClose(nullptr) {}
        std::function<void(const std::string &filename)> beforeOpen = nullptr;
        std::function<void(const std::string &filename, std::FILE *fileStream)> afterOpen = nullptr;
        std::function<void(const std::string &filename, std::FILE *fileStream)> beforeClose = nullptr;
        std::function<void(const std::string &filename)> afterClose = nullptr;
    };
    explicit FileLoggerSink(const std::string &filePath, bool truncate = false, FileEventHandler eventHandler = FileEventHandler());
    ~FileLoggerSink();
    virtual void flush() noexcept(false) override;
    virtual void setPattern(const std::string &pattern) override;
    virtual std::string pattern() const override;
    virtual void setLevel(LogLevel level);
    virtual LogLevel level() const override;
    virtual void log(const LogMsg &msg) override;
    virtual std::string getSinkName() const
    {
        return "FileLoggerSink";
    }
};

#endif // !LOGGER_H

