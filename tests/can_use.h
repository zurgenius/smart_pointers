#pragma once

#include <cstddef>

template <class T> T argument();

template <class To, class From, std::size_t = sizeof(To(argument<From>()))>
constexpr bool can_construct(int) {
    return true;
}

template <class To, class From> constexpr bool can_construct(...) { return false; }

template <class To, class From, std::size_t = sizeof(argument<To &>() = argument<From>())>
constexpr bool can_assign(int) {
    return true;
}

template <class To, class From> constexpr bool can_assign(...) { return false; }

template <class To, class From, std::size_t = sizeof((argument<To &>().reset(argument<From>()), 0))>
constexpr bool can_reset(int) {
    return true;
}

template <class To, class From> constexpr bool can_reset(...) { return false; }
