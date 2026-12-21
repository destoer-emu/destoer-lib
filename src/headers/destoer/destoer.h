#pragma once
#include <filesystem>
#include <optional>
#include <chrono>
#include <string>
#include <vector>
#include <array>
#include <span>
#include <fstream>
#include <iterator>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <assert.h>
#include <string.h>
#include <stdarg.h>
#include <limits.h>


namespace destoer
{
    
// integer typedefs
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;

using s8 = int8_t;
using s16 = int16_t;
using s32 = int32_t;
using s64 = int64_t;

using b32 = bool;
using b8 = u8;

using f32 = float;
using f64 = double;

enum class [[nodiscard]] dtr_res : u32
{
    ok,
    err
};

inline bool operator! (dtr_res res)
{
    return res == dtr_res::err;
}

inline void operator|= (dtr_res &v1, dtr_res v2)
{
    if(v2 == dtr_res::err)
    {
        v1 = dtr_res::err;
    }
}

// array
template<typename T>
struct Array
{
    T& operator [] (u32 i) 
    {
        return this->data[i];
    }

    const T& operator [] (u32 i) const
    {
        return this->data[i];
    }

    [[nodiscard]] T* begin() 
    {
        return data;
    }

    [[nodiscard]] T* end()
    {
        return data + (size / sizeof(T));
    }

    [[nodiscard]] const T* begin() const
    {
        return data;
    }

    [[nodiscard]] const T* end() const
    {
        return data + (size / sizeof(T));
    }


    explicit operator bool() const
    {
        return size != 0;
    }

    T* data = nullptr;

    // in raw bytes
    u32 size = 0;
    u32 capacity = 0;
};

// NOTE: We could use a std::span now we are on C++20 but i need to be able to manipulate the size in place for my purposes.

template<typename T>
struct Span
{
    T& operator [] (u32 i)
    {
        return this->data[i];
    }

    T* begin() 
    {
        return data;
    }

    T* end()
    {
        return data + size;
    }

    [[nodiscard]] const T* begin() const
    {
        return data;
    }

    [[nodiscard]] const T* end() const
    {
        return data + size;
    }


    explicit operator bool() const
    {
        return size != 0;
    }

    T* data = nullptr;
    u32 size = 0;
};

template<typename T>
Span<T> make_span(T* data, u32 start, u32 len)
{
    Span<T> span;
    span.data = &data[start];
    span.size = len;

    return span;
}

template<typename T>
Span<T> make_span(const Array<T>& array, u32 start, u32 len)
{
    Span<T> span;
    span.data = &array.data[start];
    span.size = len;

    return span;
}

template<typename T>
Span<T> make_span(const Span<T>& other, u32 start, u32 len)
{
    Span<T> span;
    span.data = &other.data[start];
    span.size = len;

    return span;
}



template<typename T, size_t SIZE>
Span<T> make_span(std::array<T,SIZE>& array, u32 start = 0)
{
    Span<T> span;
    span.data = &array[start];
    span.size = static_cast<u32>(array.size());

    return span;
}



template<typename T>
struct ConstSpan
{
    ConstSpan() = default;

    explicit ConstSpan(const Span<T>& span)
    {
        this->data = span.data;
        this->size = span.size;
    }

    const T& operator [] (u32 i) const
    {
        return this->data[i];
    }

    [[nodiscard]] const T* begin() 
    {
        return data;
    }

    [[nodiscard]] const T* end()
    {
        return data + size;
    }

    [[nodiscard]] const T* begin() const
    {
        return data;
    }

    [[nodiscard]] const T* end() const
    {
        return data + size;
    }


    explicit operator bool() const
    {
        return size != 0;
    }

    const T* data = nullptr;
    u32 size = 0;
};

template<typename T>
ConstSpan<T> make_const_span(const T* data, u32 start, u32 len)
{
    ConstSpan<T> span;
    span.data = &data[start];
    span.size = len;

    return span;
}

template<typename T>
ConstSpan<T> make_const_span(const Array<T>& array, u32 start, u32 len)
{
    ConstSpan<T> span;
    span.data = &array.data[start];
    span.size = len;

    return span;
}

template<typename T>
ConstSpan<T> make_const_span(const ConstSpan<T>& other, u32 start, u32 len)
{
    ConstSpan<T> span;
    span.data = &other.data[start];
    span.size = len;

    return span;
}

template<typename T>
ConstSpan<T> make_const_span(const Span<T>& other, u32 start, u32 len)
{
    ConstSpan<T> span;
    span.data = &other.data[start];
    span.size = len;

    return span;
}

template<typename T>
void copy_const_span(Span<T>& span, const ConstSpan<T>& other)
{
    memcpy(span.data,other.data,other.size * sizeof(T));
    span.size = other.size;
}


struct BitSet;

template<typename T, size_t SIZE>
ConstSpan<T> make_const_span(const std::array<T,SIZE>& array, u32 start = 0)
{
    ConstSpan<T> span;
    span.data = &array.data[start];
    span.size = static_cast<u32>(array.size());

    return span;
}


template<typename T>
void copy_const_span(Span<T>& span, const ConstSpan<T>& other)
{
    memcpy(span.data,other.data,other.size * sizeof(T));
    span.size = other.size;
}

enum class option
{
    none,
};

template<typename T>
struct [[nodiscard]] Option
{
    // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor)
    Option(const T& value) {
        this->data = value;
        this->res = dtr_res::ok;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor)
    Option([[maybe_unused]] option value) {
        this->data = {};
        this->res = dtr_res::err;
    }

    [[nodiscard]] T& value() {
        assert(this->res == dtr_res::ok);
        return this->data;
    }

    [[nodiscard]] const T& value() const {
        assert(this->res == dtr_res::ok);
        return this->data;
    }

    explicit operator bool() const
    {
        return this->res != dtr_res::err;
    }


    T data;
    dtr_res res;
};

template<typename T>
inline bool operator!(const Option<T> opt)
{
    return opt.res == dtr_res::err;
}

template<typename T>
inline const T& operator*(const Option<T>& opt)
{
    return opt.value();
}

template<typename T>
inline T operator*(Option<T>& opt)
{
    return opt.value();
}



template<typename T>
inline Option<T> option_none()
{
    Option<T> opt;
    opt.res = dtr_res::err;

    return opt;
}

template<typename T>
inline Option<T> option_some(const T& value)
{
    Option<T> opt = {value,dtr_res::ok};
    return opt;
}

template<typename T, typename E>
struct [[nodiscard]] Result
{
    // Can't nest Options<Result> without this
    Result() = default;

    // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor)
    Result(const E& error) 
    {
        this->kind = dtr_res::err;
        this->err = error;
    }

    // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor)
    Result(const T& value) 
    {
        this->kind = dtr_res::ok;
        this->data = value;
    }

    [[nodiscard]] const E& error() const
    {
        assert(this->kind == dtr_res::err);
        return this->err;
    }

    [[nodiscard]] const T& value() const 
    {
        assert(this->kind == dtr_res::ok);
        return this->data;
    }

    Option<E> remap_to_err()
    {
        if(this->kind == dtr_res::err)
        {
            return err;
        }

        return option::none;
    }

    explicit operator bool() const
    {
        return this->kind != dtr_res::err;
    }

    union
    {
        T data = {};
        E err;
    };

    dtr_res kind;
};

template<typename T, typename E>
inline bool operator!(const Result<T,E>& res)
{
    return res.kind == dtr_res::err;
}

template<typename T, typename E>
inline const T operator*(const Result<T,E>& res)
{
    return res.value();
}

template<typename T, typename E>
inline T operator*(Result<T,E>& res)
{
    return res.value();
}


template<typename T,typename E>
Result<T,E> error_or(const Option<E>& option, T& value)
{
    if(!option)
    {
        return value;
    }

    return *option;
}


struct BitSet;

struct BitSetIterator
{
    void skip_empty_bits(BitSetIterator& iter);

    explicit BitSetIterator(const BitSet& bit_set) : bit_set(bit_set)
    {
        skip_empty_bits(*this);
    }

    const BitSet& bit_set;
    u32 scanned_bits = 0;

    bool operator==(const BitSetIterator& it) const 
    {
        return this->scanned_bits == it.scanned_bits;
    }

    BitSetIterator& operator++()
    {
        skip_empty_bits(*this);
        return *this;
    }

    // The slot is always the one we have just scanned.
    u32 operator*()
    {
        return this->scanned_bits - 1;
    }

    u32 operator*() const
    {
        return this->scanned_bits - 1;
    }
};

BitSetIterator end_iter(const BitSet& bit_set);

struct BitSet
{
    [[nodiscard]] BitSetIterator begin()
    {
        return BitSetIterator(*this);
    }

    [[nodiscard]] BitSetIterator end()
    {
        return end_iter(*this);
    }

    [[nodiscard]] const BitSetIterator begin() const
    {
        return BitSetIterator(*this);
    }

    [[nodiscard]] const BitSetIterator end() const
    {
        return end_iter(*this);
    }

    u64 count = 0;
    u64 capacity = 0;
    u64 bits = 0;
    Array<u64> set;
};

const u32 BITS_PER_ENTRY = sizeof(u64) * 8;

BitSet make_bit_set(u32 bits);
void destroy_bit_set(BitSet& bit_set);
void clear_bit_set(BitSet& bit_set);
void grow_bit_set(BitSet& bit_set, u32 bits);

bool test_bit_set(const BitSet& set,u32 bit);
bool test_bit_set_intersection(const BitSet& v1, const BitSet& v2);

bool set_bit_set(BitSet& set, u32 bit);
bool set_bit_set_grow(BitSet& bit_set, u32 bit);
bool deset_bit_set(BitSet& bit_set, u32 bit);

Option<u32> bit_set_last(const BitSet& bit_set);
Option<u32> bit_set_first(const BitSet& bit_set);

// NOTE: These must be the same size
bool bit_set_union(BitSet& v1, const BitSet& v2);
bool bit_set_difference(BitSet& v1, const BitSet& v2, const BitSet& v3);


// dynamic string
using StringBuffer = Array<char>;

// allocator
struct ArenaAllocator;

// string
struct String;
bool string_equal(const String& str1, const String& str2);
u32 hash_string(const String& str, u32 hash);
String make_static_string(const char* str, u32 len);

// NOTE: this is designed as a 'view' string it never owns the memory it points to to
struct String
{
    String() = default;

    // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor)
    constexpr String(const char* str) : buf(str)
    {
        buf = str;

        while(str[size])
        {
            size++;
        }
    }

    char operator[] (u32 idx) const
    {
        return this->buf[idx];
    }

    bool operator== (const String& other) const
    {
        return string_equal(*this,other);
    }

    bool operator!= (const String& other) const 
    {
        return !string_equal(*this,other);
    }

    explicit operator bool() const
    {
        return this->size != 0;
    }


    const char* buf = nullptr;

    // NOTE: there is a extra null term on the buf
    // after the size of C string compat
    u32 size = 0;
};

    
inline bool operator! (const String& str)
{
    return str.size == 0;
}

bool string_equal(const String& str1, const String& str2);

String string_offset(const String& str, u32 offset);
String string_slice(const String& str, u32 offset, u32 len);

Option<u32> string_find(const String& str, const String& search);
bool string_contains(const String& str, const String& search);

void push_char(ArenaAllocator& allocator, StringBuffer &buffer, char v);
void push_char(StringBuffer& buffer, char c);

void push_string(StringBuffer& buffer, const String &str);
void push_string(ArenaAllocator& allocator, StringBuffer& buffer, const String &str);

String make_string(StringBuffer& buffer);
String make_string(ArenaAllocator& allocator,const char* str, u32 size);
String make_string(ArenaAllocator& allocator,const char* str);
String make_static_string(const char* str, u32 size);

bool string_ends_with(const String& str, const String& needle);

u32 hash_slot(u32 size, const String& name);

String copy_string(ArenaAllocator& allocator, const String& in);
String cat_string(ArenaAllocator& allocator, const String &v1, const String& v2);
bool contains_ext(const String& str);
String extract_path(const String& filename);

std::pair<StringBuffer,b32> read_str_buf(const String &filename);

template<typename T>
struct [[nodiscard]] BucketIterator
{
    void skip_empty_buckets()
    {
        while(bucket_idx < count(buckets) && count(buckets[bucket_idx]) == 0)
        {
            bucket_idx++;
        }
    }

    explicit BucketIterator(Array<Array<T>> buckets)
    {
        this->buckets = buckets;
        skip_empty_buckets();
    }

    size_t bucket_idx = 0;
    size_t data_idx = 0;
    size_t iterated = 0;
    Array<Array<T>> buckets;   

    bool operator==(const BucketIterator<T>& it) const 
    {
        return iterated == it.iterated;
    }

    BucketIterator<T>& operator++()
    {
        iterated++;
        data_idx++;

        if(data_idx >= count(buckets[bucket_idx]))
        {
            bucket_idx++;
            data_idx = 0;

            skip_empty_buckets();
        }

        return *this;
    }

    T& operator*()
    {
        auto& bucket = buckets[bucket_idx];
        return bucket[data_idx];
    }

    const T& operator*() const
    {
        auto& bucket = buckets[bucket_idx];
        return bucket[data_idx];
    }
};

template<typename T>
BucketIterator<T> end_iter(const Array<Array<T>> buf, size_t size)
{
    BucketIterator<T> it(buf);
    it.iterated = size;

    return it;
}

// hash table
template<typename Key,typename T>
struct HashNode
{
    Key key = {};
    T v = {};
};


template<typename Key,typename T>
using HashBucket = Array<HashNode<Key,T>>;

template<typename Key,typename T>
struct HashTable
{
    using HashNodeType = HashNode<Key,T>;

    BucketIterator<HashNodeType> begin()
    {
        return BucketIterator<HashNodeType>(buf);
    }

    BucketIterator<HashNodeType> end()
    {
        return end_iter(buf,size);
    }

    const BucketIterator<HashNodeType> begin() const
    {
        return BucketIterator<HashNodeType>(buf);
    }

    const BucketIterator<HashNodeType> end() const
    {
        return end_iter(buf,size);
    }


    u32 size = 0;

    // NOTE: Must be sized at a power of two
    Array<HashBucket<Key,T>> buf;
};

template<typename T>
using SetBucket = Array<T>;

template<typename T>
struct Set
{
    BucketIterator<T> begin()
    {
        return BucketIterator<T>(buf);
    }

    BucketIterator<T> end()
    {
        return end_iter(buf,size);
    }

    const BucketIterator<T> begin() const
    {
        return BucketIterator<T>(buf);
    }

    const BucketIterator<T> end() const
    {
        return end_iter(buf,size);
    }

    u32 size = 0;

    // NOTE: Must be sized at a power of two
    Array<SetBucket<T>> buf;   
};

static constexpr u32 HASH_TABLE_DEFAULT_SIZE = 256;
static constexpr s32 INVALID_HASH_SLOT = -1;

struct Arena
{
    // how much have we used?
    u32 len = 0; 

    // how much do we have total?
    u32 size = 0;

    // underyling memory
    void* buf = nullptr;
};



// for now just have a single pool
// and dont deal with it getting exhausted
struct ArenaAllocator
{
    // NOLINTNEXTLINE
    std::array<Arena,32> arena;
    u32 size = 0;
};

void* allocate(ArenaAllocator& allocator, u32 size);
Arena& cur_arena(ArenaAllocator& allocator);
void reserve_end(Arena& arena,u32 size);
ArenaAllocator make_allocator(u32 size);
void destroy_allocator(ArenaAllocator &allocator);

void print_line(const String& filename,u32 line);

#include <destoer/bit-ops.inl>
#include <destoer/stl-helpers.inl>

#include <destoer/array.inl>
#include <destoer/hash_table.inl>
#include <destoer/set.inl>
#include <destoer/heap_sort.inl>

// stl helpers
dtr_res read_bin(const std::string& filename, std::vector<u8>& buf);
dtr_res write_bin(const std::string &filename, std::vector<uint8_t> &buf);
std::pair<std::vector<std::string>,b32> read_dir_tree(const std::string &file_path);
std::string name_from_path(const std::string& name);
std::vector<std::string> filter_ext(const std::vector<std::string> &files,const std::string &str);

// is there a nicer way to do this?
size_t get_remaining_ifstream_size(std::ifstream &fp);


std::string remove_ext(const std::string &str);
std::string get_save_file_name(const std::string &filename);


[[noreturn]]
void unimplemented(const char *fmt, ...);

[[noreturn]]
void crash_and_burn(const char *fmt, ...);
void log(b32 cond,const char *fmt, ...);

}