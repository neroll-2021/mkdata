#ifndef JXNU_ART_MAKE_DATA_HPP
#define JXNU_ART_MAKE_DATA_HPP

#include <cassert>
#include <algorithm>
#include <cerrno>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <numeric>
#include <ostream>
#include <random>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace mkdata {

template <typename... Args, typename T, std::size_t... Is>
void output_to_streams_impl(std::tuple<Args...> &streams, T &&val, std::index_sequence<Is...>) {
    ((std::get<Is>(streams) << std::forward<T>(val)), ...);
}

template <typename... Args, typename T>
void output_to_streams(std::tuple<Args...> &streams, T &&val) {
    output_to_streams_impl(streams, std::forward<T>(val),
                           std::make_index_sequence<sizeof...(Args)>{});
}

template <typename... Args>
class channel {
public:
    static_assert(sizeof...(Args) > 0, "at least one ostream should be provided");

    explicit channel(Args &...streams) : out_streams_(streams...) {}

    template <typename T>
    channel &output(T &&val) {
        output_to_streams(out_streams_, std::forward<T>(val));
        return *this;
    }

    template <typename T>
    channel &operator<<(T &&val) {
        output(std::forward<T>(val));
        return *this;
    }

    channel &operator<<(std::ostream &(*manipulator)(std::ostream &)) {
        output(manipulator);
        return *this;
    }

private:
    std::tuple<Args &...> out_streams_;
};

inline std::ofstream make_ofstream(const std::string &filename) {
    std::ofstream file(filename, std::ios::trunc);
    if (!file.is_open())
        throw std::system_error(errno, std::generic_category());
    return file;
}

struct random_engine {
    random_engine() = delete;

    static std::default_random_engine &instance() {
        static std::default_random_engine engine(std::random_device{}());
        return engine;
    }
};

template <typename T, typename = void>
struct random_generator {};

template <typename T>
struct random_generator<T, std::enable_if_t<std::is_integral_v<T>>> {
    T operator()(T min, T max) {
        std::uniform_int_distribution dist(min, max);
        return dist(random_engine::instance());
    }
};

template <>
struct random_generator<bool> {
    bool operator()() {
        std::uniform_int_distribution dist(0, 1);
        return dist(random_engine::instance());
    }
};

#define LOWER      "abcdefghijklmnopqrstuvwxyz"
#define UPPER      "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
#define DIGIT      "0123456789"
#define WHITESPACE " \r\n\t"

template <>
struct random_generator<char> {
    char operator()(char min = 32, char max = 126) {
        std::uniform_int_distribution<int> dist(min, max);
        return static_cast<char>(dist(random_engine::instance()));
    }

    char operator()(std::string_view charset) {
        assert(!charset.empty());
        std::uniform_int_distribution<std::size_t> dist(0, charset.size() - 1);
        return charset[dist(random_engine::instance())];
    }

private:
    std::string_view chars_ = DIGIT UPPER LOWER WHITESPACE;
};

// #undef LOWER
// #undef UPPER
// #undef DIGIT
// #undef WHITESPACE

template <typename T>
struct random_generator<T, std::enable_if_t<std::is_floating_point_v<T>>> {
    T operator()(T min, T max) {
        std::uniform_real_distribution dist(min, max);
        return dist(random_engine::instance());
    }
};

template <typename RandomAccessIterator, typename T>
void random_permutation(RandomAccessIterator first, RandomAccessIterator last, T init) {
    std::iota(first, last, init);
    std::shuffle(first, last, random_engine::instance());
}

template <typename IntType = long long>
std::vector<IntType> random_permutation(std::size_t size, IntType init = 1) {
    std::vector<IntType> nums(size);
    random_permutation(nums.begin(), nums.end(), init);
    return nums;
}

template <typename T>
std::string random_string(std::size_t size, const std::function<T()>& generator) {
    std::string result;
    result.reserve(size);
    while (size--) {
        result.push_back(generator());
    }
    return result;
}

std::string random_string(std::size_t size, char begin, char end) {
    random_generator<char> generator;
    return random_string<char>(size, [begin, end, &generator](){
        return generator(begin, end);
    });
}

std::string random_upper(std::size_t size) {
    return random_string(size, 'A', 'Z');
}

std::string random_lower(std::size_t size) {
    return random_string(size, 'a', 'z');
}

std::string random_alpha(std::size_t size) {
    random_generator<char> generator;
    return random_string<char>(size, [&generator](){
        return generator(LOWER UPPER);
    });
}

std::string random_digit(std::size_t size) {
    return random_string(size, '0', '9');
}

std::string random_alnum(std::size_t size) {
    random_generator<char> generator;
    return random_string<char>(size, [&generator](){
        return generator(LOWER UPPER DIGIT);
    });
}

} // namespace mkdata

template <typename T>
std::ostream &operator<<(std::ostream &os, const std::vector<T> &vec) {
    for (std::size_t i = 0 ;i < vec.size(); i++) {
        if (i != 0)
            os << ' ';
        os << vec[i];
    }
    return os;
}

#endif