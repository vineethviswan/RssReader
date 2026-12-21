//
// Created by Vineeth on 11/16/2026.
//
#pragma once

#ifndef RSSREADER_ERROR_HPP
#define RSSREADER_ERROR_HPP

#include <expected>
#include <string>
#include <string_view>

namespace rss
{
    enum class ErrorCode
    {
        InvalidArgument, NotFound, AlreadyExists,
        Network, Parse, Database, Config, Io,
        Unsupported, Internal
    };

    struct Error
    {
        ErrorCode code = {ErrorCode::Internal};
        std::string message;
    };

    template <class T> using Result = std::expected<T, Error>;

    [[nodiscard]] inline std::unexpected<Error> MakeError(ErrorCode code, std::string msg)
    {
        return std::unexpected<Error>{Error{.code = code, .message = std::move(msg)}};
    }

    [[nodiscard]] inline std::string_view ToString(const ErrorCode code) noexcept
    {
        switch (code)
        {
        case ErrorCode::InvalidArgument:
            return "Invalid argument";
        case ErrorCode::NotFound:
            return "Not found";
        case ErrorCode::AlreadyExists:
            return "Already exists";
        case ErrorCode::Network:
            return "Network error";
        case ErrorCode::Parse:
            return "Parse error";
        case ErrorCode::Database:
            return "Database error";
        case ErrorCode::Config:
            return "Config error";
        case ErrorCode::Io:
            return "I/O error";
        case ErrorCode::Unsupported:
            return "Unsupported error";
        case ErrorCode::Internal:
            return "Internal error";
        default:
            return "Unknown error";
        }
    }
}

#endif //RSSREADER_ERROR_HPP
