/**
 * @file simd_utils.hpp
 * @brief SIMD utilities using SIMDe for cross-platform portability
 *
 * Provides portable SIMD abstractions using SIMDe library, enabling
 * x86 SSE/AVX code to run on ARM NEON without rewriting.
 * Target speedup: 30-48% on NEON, 2-4x on AVX2.
 */

#ifndef VISION360_OPTIMIZATION_SIMD_UTILS_HPP
#define VISION360_OPTIMIZATION_SIMD_UTILS_HPP

#include "core/config.hpp"
#include "core/types.hpp"

#ifdef ENABLE_SIMD
// SIMDe provides portable SIMD - x86 intrinsics work on ARM via NEON
#define SIMDE_ENABLE_NATIVE_ALIASES
#include <simde/x86/avx2.h>
#include <simde/x86/sse4.2.h>
#include <simde/arm/neon.h>
#endif

#include <cstdint>
#include <cstring>

namespace vision360 {
namespace simd {

/**
 * @brief Check if SIMD is available at runtime
 */
inline bool isSIMDAvailable() {
#ifdef ENABLE_SIMD
    return true;
#else
    return false;
#endif
}

/**
 * @brief Get SIMD vector width in bytes
 */
inline constexpr size_t getVectorWidth() {
#ifdef SUPPORTS_AVX
    return 32; // AVX: 256-bit
#elif defined(SUPPORTS_SSE) || defined(SUPPORTS_NEON)
    return 16; // SSE/NEON: 128-bit
#else
    return 4;  // Scalar fallback
#endif
}

/**
 * @brief Get number of float elements per vector
 */
inline constexpr size_t getFloatVectorSize() {
    return getVectorWidth() / sizeof(float);
}

/**
 * @brief Get number of uint8_t elements per vector
 */
inline constexpr size_t getUint8VectorSize() {
    return getVectorWidth();
}

/**
 * @brief Align pointer to SIMD boundary
 */
template<typename T>
inline T* alignPointer(T* ptr) {
    constexpr size_t alignment = getVectorWidth();
    uintptr_t addr = reinterpret_cast<uintptr_t>(ptr);
    uintptr_t aligned = (addr + alignment - 1) & ~(alignment - 1);
    return reinterpret_cast<T*>(aligned);
}

/**
 * @brief Check if pointer is SIMD-aligned
 */
template<typename T>
inline bool isAligned(const T* ptr) {
    return (reinterpret_cast<uintptr_t>(ptr) % getVectorWidth()) == 0;
}

/**
 * @brief SIMD-aligned memory allocator
 */
template<typename T>
class AlignedAllocator {
public:
    using value_type = T;

    AlignedAllocator() = default;

    template<typename U>
    AlignedAllocator(const AlignedAllocator<U>&) {}

    T* allocate(size_t n) {
        constexpr size_t alignment = getVectorWidth();
        void* ptr = nullptr;

#ifdef _WIN32
        ptr = _aligned_malloc(n * sizeof(T), alignment);
#else
        if (posix_memalign(&ptr, alignment, n * sizeof(T)) != 0) {
            ptr = nullptr;
        }
#endif

        if (!ptr) {
            throw std::bad_alloc();
        }
        return static_cast<T*>(ptr);
    }

    void deallocate(T* ptr, size_t) {
#ifdef _WIN32
        _aligned_free(ptr);
#else
        free(ptr);
#endif
    }
};

/**
 * @brief RAII wrapper for SIMD-aligned memory
 */
template<typename T>
class AlignedBuffer {
public:
    explicit AlignedBuffer(size_t size)
        : size_(size)
        , data_(allocator_.allocate(size))
    {}

    ~AlignedBuffer() {
        if (data_) {
            allocator_.deallocate(data_, size_);
        }
    }

    // Prevent copying
    AlignedBuffer(const AlignedBuffer&) = delete;
    AlignedBuffer& operator=(const AlignedBuffer&) = delete;

    // Allow moving
    AlignedBuffer(AlignedBuffer&& other) noexcept
        : size_(other.size_)
        , data_(other.data_)
    {
        other.data_ = nullptr;
        other.size_ = 0;
    }

    T* data() { return data_; }
    const T* data() const { return data_; }
    size_t size() const { return size_; }

    T& operator[](size_t i) { return data_[i]; }
    const T& operator[](size_t i) const { return data_[i]; }

private:
    size_t size_;
    T* data_;
    AlignedAllocator<T> allocator_;
};

/**
 * @brief Platform-specific SIMD intrinsic wrappers
 */
namespace intrinsics {

#ifdef ENABLE_SIMD

/**
 * @brief Load 4 floats from aligned memory
 */
inline simde__m128 load_ps(const float* ptr) {
    return simde_mm_load_ps(ptr);
}

/**
 * @brief Load 4 floats from unaligned memory
 */
inline simde__m128 loadu_ps(const float* ptr) {
    return simde_mm_loadu_ps(ptr);
}

/**
 * @brief Store 4 floats to aligned memory
 */
inline void store_ps(float* ptr, simde__m128 vec) {
    simde_mm_store_ps(ptr, vec);
}

/**
 * @brief Store 4 floats to unaligned memory
 */
inline void storeu_ps(float* ptr, simde__m128 vec) {
    simde_mm_storeu_ps(ptr, vec);
}

/**
 * @brief Add two float vectors
 */
inline simde__m128 add_ps(simde__m128 a, simde__m128 b) {
    return simde_mm_add_ps(a, b);
}

/**
 * @brief Multiply two float vectors
 */
inline simde__m128 mul_ps(simde__m128 a, simde__m128 b) {
    return simde_mm_mul_ps(a, b);
}

/**
 * @brief Fused multiply-add (a * b + c)
 */
inline simde__m128 fmadd_ps(simde__m128 a, simde__m128 b, simde__m128 c) {
#ifdef SIMDE_X86_FMA_NATIVE
    return simde_mm_fmadd_ps(a, b, c);
#else
    return simde_mm_add_ps(simde_mm_mul_ps(a, b), c);
#endif
}

/**
 * @brief Set all elements to same value
 */
inline simde__m128 set1_ps(float value) {
    return simde_mm_set1_ps(value);
}

/**
 * @brief Set vector to zero
 */
inline simde__m128 setzero_ps() {
    return simde_mm_setzero_ps();
}

#ifdef SUPPORTS_AVX

/**
 * @brief Load 8 floats from aligned memory (AVX)
 */
inline simde__m256 load256_ps(const float* ptr) {
    return simde_mm256_load_ps(ptr);
}

/**
 * @brief Store 8 floats to aligned memory (AVX)
 */
inline void store256_ps(float* ptr, simde__m256 vec) {
    simde_mm256_store_ps(ptr, vec);
}

/**
 * @brief Add two AVX float vectors
 */
inline simde__m256 add256_ps(simde__m256 a, simde__m256 b) {
    return simde_mm256_add_ps(a, b);
}

/**
 * @brief Multiply two AVX float vectors
 */
inline simde__m256 mul256_ps(simde__m256 a, simde__m256 b) {
    return simde_mm256_mul_ps(a, b);
}

#endif // SUPPORTS_AVX

#endif // ENABLE_SIMD

} // namespace intrinsics

/**
 * @brief Performance counter for SIMD benchmarking
 */
class SIMDBenchmark {
public:
    SIMDBenchmark() : simdTime_(0), scalarTime_(0) {}

    void recordSIMDTime(double ms) { simdTime_ = ms; }
    void recordScalarTime(double ms) { scalarTime_ = ms; }

    double getSpeedup() const {
        return scalarTime_ > 0 ? scalarTime_ / simdTime_ : 0.0;
    }

    double getSIMDTime() const { return simdTime_; }
    double getScalarTime() const { return scalarTime_; }

    void print() const {
        LOG_INFO("SIMD Performance:");
        LOG_INFO("  Scalar time: ", scalarTime_, " ms");
        LOG_INFO("  SIMD time: ", simdTime_, " ms");
        LOG_INFO("  Speedup: ", getSpeedup(), "x");
    }

private:
    double simdTime_;
    double scalarTime_;
};

} // namespace simd
} // namespace vision360

#endif // VISION360_OPTIMIZATION_SIMD_UTILS_HPP
