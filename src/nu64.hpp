#ifndef NU64_HPP
#define NU64_HPP

#include <cstdint>
#include <exception>
#include <optional>
#include <limits>
#include <functional>
#include <type_traits>
#include <format>


template<typename T, size_t indir = 10>
struct wrap {
    union {
        T* value;
        wrap<T, indir-1>* wrapper;
    } data { nullptr };

public:

    wrap(T* ptr) noexcept { 
        if constexpr (indir == 0) {
            data.value = ptr;
        } else {
            data.wrapper = new wrap<T, indir-1>{ ptr };
        }
    }

    constexpr wrap(const wrap<T, indir>& other) = delete;

    constexpr wrap(wrap<T, indir>&& other) noexcept : data{other.data} { 
        if constexpr (indir == 0) {
            other.data.value = nullptr;
        } else {
            other.data.wrapper = nullptr;
        }
    }

    ~wrap() {
        if constexpr (indir == 0) {
            delete data.value;
        } else {
            delete data.wrapper;
        }
    }

    auto unwrap_ptr(this auto& self) {
        if constexpr (indir == 0) {
            return self.data.value;
        } else {
            return self.data.wrapper->unwrap_ptr();
        }
    }

    auto unwrap(this auto& self) {
        auto ptr = self.unwrap_ptr();

        if constexpr (std::is_const_v<decltype(self)>) {
            using ref = std::reference_wrapper<const T>;
            using opt = std::optional<ref>;

            if (ptr != nullptr) {
                return opt { *ptr };
            } else {
                return opt { std::nullopt };
            }
        } else {
            using ref = std::reference_wrapper<T>;
            using opt = std::optional<ref>;

            if (ptr != nullptr) {
                return opt { *ptr };
            } else {
                return opt { std::nullopt };
            }
        }
    }

    auto wrapsNull() {
        return unwrap_ptr() != nullptr;
    }

    auto& operator*(this auto& self) {
        return *(self.unwrap_ptr());
    }

    auto operator->(this auto& self) {
        return self.unwrap_ptr();
    }
};



class nu64;

namespace std {
    template<>
    struct numeric_limits<nu64> {

        static constexpr uint64_t max_uint64_t();
        static nu64 max();
        static nu64 nan();
    };

}

class not_a_number_exception : std::exception {

    const char* what() const noexcept override {
        return "Not A Number";
    }

};

class addition_failure : std::exception {

    const char * what() const noexcept override {
        return "Addition Failed";
    }

};

namespace newarith::detail {

    class nu64impl {
        
        uint64_t num;

        friend class ::nu64;

        constexpr uint64_t get_noexcept() {
            return num;
        }

    public:

        explicit constexpr nu64impl(uint64_t num) noexcept : num{num} { }

        constexpr uint64_t get_num() {
            if (num <= std::numeric_limits<nu64>::max_uint64_t()) {
                return num;
            }
            throw not_a_number_exception();
        }

    };

    nu64impl operator+(nu64impl n1, nu64impl n2);
}

class nu64 {

    using lim = std::numeric_limits<nu64>;

    wrap<newarith::detail::nu64impl> wrapper;

    friend struct std::hash<nu64>;
    friend struct std::formatter<nu64, char>;

    uint64_t get() const {
        return wrapper.unwrap_ptr()->get_num();
    }

    uint64_t get_noexcept() const {
        return wrapper.unwrap_ptr()->get_noexcept();
    }

public:

    nu64(uint64_t num) : wrapper { new newarith::detail::nu64impl { num } } { }

    nu64(const nu64& other) : wrapper { new newarith::detail::nu64impl { other.get_noexcept() } } { }

    nu64 operator+(const nu64& other) const {
        newarith::detail::nu64impl* ptr1 = wrapper.unwrap_ptr();
        newarith::detail::nu64impl* ptr2 = other.wrapper.unwrap_ptr();

        if (ptr1 == nullptr or ptr2 == nullptr) {
            return lim::nan();
        }

        newarith::detail::nu64impl& i1 = *ptr1;
        newarith::detail::nu64impl& i2 = *ptr2;

        auto res = i1 + i2;

        return nu64 { res.get_num() };
    }

    bool is_nan() const {
        auto unwrap = wrapper.unwrap();

        if (not unwrap.has_value()) {
            return true;
        }

        newarith::detail::nu64impl& num = *unwrap;

        return num.get_noexcept() >= lim::max_uint64_t();
    }

};


namespace std {


    inline constexpr uint64_t numeric_limits<nu64>::max_uint64_t() {
        uint64_t pow54 = 1;

        for (int i = 0; i < 54; ++i) {
            pow54 *= 2;
        }

        uint64_t max_val = pow54 - 1;

        return max_val;
    }

    inline nu64 numeric_limits<nu64>::max() {
        return nu64 { max_uint64_t() };
    }

    inline nu64 numeric_limits<nu64>::nan() {
        return nu64 { std::numeric_limits<nu64>::max_uint64_t() + 1 };
    }


    template<>
    struct hash<nu64> {
        size_t operator()(const nu64& n) const {

            std::hash<uint64_t> hash;

            if (n.is_nan()) {
                return hash(std::numeric_limits<nu64>::nan().get());
            }
            
            return hash(n.get());
        }
    };

    template<>
    struct formatter<nu64, char> {

        std::formatter<std::string_view, char> fmt{};

        template<typename ParseCtx>
        constexpr ParseCtx::iterator parse(ParseCtx& ctx) {
            return fmt.parse(ctx);
        }

        template<typename FmtCtx>
        FmtCtx::iterator format(const nu64& num, FmtCtx& ctx) const {
            if (num.is_nan()) {
                return fmt.format("NaN", ctx);
            }
            return fmt.format(std::to_string(num.get()), ctx);
        }
    };
}

template<typename T, std::enable_if_t<not std::is_same_v<T, nu64>, bool> = true>
std::string operator+(const nu64& num, const T& other) {
    return std::format("{}{}", num, other);
}

template<typename T, std::enable_if_t<not std::is_same_v<T, nu64>, bool> = true>
std::string operator+(const T& other, const nu64& num) {
    return std::format("{}{}", other, num);
}

template<typename T, std::enable_if_t<not std::is_same_v<T, nu64>, bool> = true>
bool operator==(const nu64& num, const T& other) {
    auto n = std::format("{}", num);
    auto o = std::format("{}", other);

    return o == n;
}

template<typename T, std::enable_if_t<not std::is_same_v<T, nu64>, bool> = true>
auto operator==(const T& other, const nu64& num) {
    return num == other;
}

#endif
