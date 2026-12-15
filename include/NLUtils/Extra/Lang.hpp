#pragma once
#include <string>
#include <algorithm>
#include <any>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <typeinfo>
#include <utility>

//for cycles
#define forel for (auto
#define inside(obj) : obj)

//types
typedef uint64_t NLID_int;
typedef std::string NLID_string;

#define search_value auto __nlFindValue__ =
#define in_map(map) ;([](auto& v, auto& m) -> bool { return m.find(v) != m.end(); })(__nlFindValue__, map)
#define in_string(cstring) ;([](auto& v, std::string s) -> bool { return s.find(v) != std::string::npos; })(__nlFindValue__, cstring)
#define in_vector(vec) ;([](auto& v, auto& cont) -> bool { return std::find(cont.begin(), cont.end(), v) != cont.end(); })(__nlFindValue__, vec)

//COMPLEX 
namespace NLEL {

namespace PtrType {
    inline constexpr std::integral_constant<int, 0> Shared{};
    inline constexpr std::integral_constant<int, 1> Unique{};
    inline constexpr std::integral_constant<int, 2> Raw{};
}

class Constructed;

class ConstdRes {
    const std::any& prototypeRef;

    explicit ConstdRes(const std::any& proto) : prototypeRef(proto) {}
    friend class Constructed;

public:
    ConstdRes(const ConstdRes&) = delete;
    ConstdRes(ConstdRes&&) = delete;
    ConstdRes& operator=(const ConstdRes&) = delete;
    ConstdRes& operator=(ConstdRes&&) = delete;

    template <typename T>
    operator T() && {
        static_assert(!std::is_same_v<std::decay_t<T>, ConstdRes>, "Do not use 'auto' with construct() Specify an explicit type.");
        if (const auto* ptr = std::any_cast<T>(&prototypeRef)) return *ptr;
        throw std::bad_cast();
    }
};

class Constructed {
    std::any prototype;
    void (*cloneAsPtrCb)(const void* prototypeAnyPtr, void*& outRawPtr, void (*&outDeleter)(void*)) = nullptr;
    void (*probeInheritanceCb)() = nullptr;

    template <typename OutType, int Kind>
    auto createPtrImpl() const {
        static_assert(!std::is_void_v<OutType>, "OutType cannot be void.");
        static_assert(Kind >= 0 && Kind <= 2, "Invalid PtrType. Use PtrType::Shared, PtrType::Unique, or PtrType::Raw.");

        if (!prototype.has_value() || !cloneAsPtrCb) throw std::runtime_error("Attempted to call construct_as_ptr() on an empty 'constructed'");

        OutType* castedPtr = nullptr;
        void* rawOriginal = nullptr;
        void (*deleter)(void*) = nullptr;

        try {
            cloneAsPtrCb(&prototype, rawOriginal, deleter);
        }
        catch (OutType* ptr) {
            castedPtr = ptr;
        }
        catch (...) {
            if (!rawOriginal) throw;
            if (deleter) deleter(rawOriginal);
            throw std::bad_cast();
        }

        if constexpr (Kind == 2) return castedPtr;
        else if constexpr (Kind == 1) return std::unique_ptr<OutType>(castedPtr);
        else return std::shared_ptr<OutType>(castedPtr, [rawOriginal, deleter](OutType*) { deleter(rawOriginal); });
    }

public:
    Constructed() = default;

    template <typename T, typename... Args>
    static Constructed createFor(Args&&... args) {
        static_assert(!std::is_void_v<T>, "Cannot create constructed for void.");
        static_assert(std::is_constructible_v<T, Args...>, "Class T cannot be constructed with these arguments");
        static_assert(std::is_copy_constructible_v<T>, "Class T must be copy-constructible");

        Constructed instance;
        instance.prototype.emplace<T>(std::forward<Args>(args)...);

        instance.cloneAsPtrCb = [](const void* prototypeAnyPtr, void*& outRawPtr, void (*&outDeleter)(void*)) {
            const auto* protoAny = static_cast<const std::any*>(prototypeAnyPtr);
            const T* constPtr = std::any_cast<T>(protoAny);
            T* copy = new T(*constPtr);
            outRawPtr = copy;
            outDeleter = [](void* p) { delete static_cast<T*>(p); };
            throw copy;
        };

        instance.probeInheritanceCb = []() { throw static_cast<const T*>(nullptr); };

        return instance;
    }

    ConstdRes construct() const {
        if (!prototype.has_value()) throw std::runtime_error("Attempted to call construct() on an empty 'constructed'");
        return ConstdRes(prototype);
    }

    template <typename OutType>
    OutType construct_at() const {
        if (!prototype.has_value()) throw std::runtime_error("Attempted to call construct_at() on an empty 'constructed'");
        if (const auto* ptr = std::any_cast<OutType>(&prototype)) return *ptr;
        throw std::bad_cast();
    }

    template <typename OutType, int Kind = 0>
    auto construct_as_ptr(std::integral_constant<int, Kind> = PtrType::Shared) const {
        return createPtrImpl<OutType, Kind>();
    }

    template <typename T>
    bool is_exact() const noexcept {
        return prototype.type() == typeid(T);
    }

    template <typename TargetType>
    bool is() const noexcept {
        static_assert(!std::is_void_v<TargetType>, "TargetType cannot be void.");
        if (!prototype.has_value()) return false;
        if (prototype.type() == typeid(TargetType)) return true;

        if (probeInheritanceCb) {
            try {
                probeInheritanceCb();
            }
            catch (const TargetType*) {
                return true;
            }
            catch (...) {
                return false;
            }
        }
        return false;
    }

    bool operator==(const Constructed& other) const noexcept {
        return prototype.type() == other.prototype.type();
    }

    bool operator!=(const Constructed& other) const noexcept {
        return !(*this == other);
    }

    explicit operator bool() const noexcept {
        return prototype.has_value();
    }
};

template <typename T, typename... Args>
Constructed make_constructed(Args&&... args) {
    return Constructed::createFor<T>(std::forward<Args>(args)...);
}

}

#define constructed NLEL::Constructed
