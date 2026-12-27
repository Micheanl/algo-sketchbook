#pragma once

#include <functional>
#include <initializer_list>
#include <string_view>

struct Trial {
    std::string_view name;
    std::function<void()> run;
};

void observe(const void* result);

template <class T> void keep(const T& value) { observe(&value); }

void measure(std::string_view input, std::initializer_list<Trial> trials);
void header();
