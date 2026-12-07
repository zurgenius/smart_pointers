#pragma once

#include <cstddef>

template <class T> T argument();

template <class To, class From, std::size_t = sizeof(To(argument<From>()))>
bool can_construct(int) {
    return true;
}

template <class To, class From> bool can_construct(...) { return false; }

template <class To, class From, std::size_t = sizeof(argument<To &>() = argument<From>())>
bool can_assign(int) {
    return true;
}

template <class To, class From> bool can_assign(...) { return false; }

template <class To, class From,
          std::size_t = sizeof((argument<To &>().replace_resource(argument<From>()), 0))>
bool can_replace_resource(int) {
    return true;
}

template <class To, class From> bool can_replace_resource(...) { return false; }
