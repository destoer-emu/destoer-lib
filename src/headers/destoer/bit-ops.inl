
// bit operations (make sure these are inlined in all build types)
template<typename T>
inline b32 in_range(T v, T min, T max)
{
    return v >= min && v <= max;
}

inline u64 set_bit(u64 v, u32 bit)
{
    return v | (1ULL << bit);
}

inline u64 deset_bit(u64 v, u32 bit)
{
    return v & ~(1ULL << bit);
}

inline b32 is_set(u64 v, u32 bit)
{
    return (v >> bit) & 1;
}

inline b32 set_if_set(b32 b, u64 v, u32 bit)
{
    if(is_set(v,bit))
    {
        return true;
    }

    return b;
}

inline b32 deset_if_set(b32 b, u64 v, u32 bit)
{
    if(is_set(v,bit))
    {
        return false;
    }

    return b;
}

inline u64 set_bitset_if_set(u64 set, u64 v, u64 b1, u64 b2)
{
	if(is_set(v,b1))
	{
		set = set_bit(set,b2);
	}

	return set;
}

inline u64 deset_bitset_if_set(u64 set, u64 v, u64 b1, u64 b2)
{
	if(is_set(v,b1))
	{
		set = deset_bit(set,b2);
	}

	return set;
}


inline u64 popcount(u64 v)
{
#if defined __GNUC__
    return __builtin_popcount(v);
#else
    u32 count = 0;
    for(u32 i = 0; i < sizeof(v) * 8; i++)
    {
        count += is_set(v,i);
    }

    return count;
#endif
}


static constexpr u32 FFS_EMPTY = 64;

inline u32 ffs(u64 v)
{
#if defined __GNUC__
    if(v == 0)
    {
        return FFS_EMPTY;
    }

    return __builtin_ctzl(v);
#else
    for(u32 i = 0; i < 64; i++)
    {
        if(is_set(v,i))
        {
            return i;
        }
    }

    return FFS_EMPTY;
#endif
}

static constexpr u32 FLS_EMPTY = 64;

inline u32 fls(u64 v)
{
#if defined __GNUC__
    if(v == 0)
    {
        return FLS_EMPTY;
    }

    const u32 LAST_BIT = 63;

    return LAST_BIT - __builtin_clzl(v);
#else
    for(s32 i = LAST_BIT; i >= 0; i--)
    {
        if(is_set(v,i))
        {
            return LAST_BIT - i;
        }
    }

    return FLS_EMPTY;
#endif
}


// TODO: make this use compilier builtins where avaible
template<typename T>
inline T bswap(T x)
{
	auto *buf = reinterpret_cast<unsigned char *>(&x);
	for(size_t i = 0; i < sizeof(x) / 2; i++)
	{
		std::swap(buf[i],buf[sizeof(x)-i-1]);
	}
	memcpy(&x,buf,sizeof(x));
	return x;
}

// std::rotr and std::rotl in c++20 probs should be used
// for now https://stackoverflow.com/questions/776508/best-practices-for-circular-shift-rotate-operations-in-c


inline u32 rotl(u32 n,u32 c)
{
    const u32 mask = (CHAR_BIT*sizeof(n) - 1);  
    c &= mask;
    return (n<<c) | (n>>( (-c)&mask ));
}

inline u32 rotr(u32 n, u32 c)
{
    u32 mask = (CHAR_BIT*sizeof(n) - 1);
    c &= mask;
    return (n>>c) | (n<<( (-c)&mask ));
}


// this checks if the msb (sign) changes to something it shouldn't
// during arithmetic
template <typename T,typename U, typename X>
inline b32 did_overflow(T v1, U v2, X ans)
{
    return  is_set((v1 ^ ans) & (v2 ^ ans),(sizeof(T)*CHAR_BIT)-1); 
}



/*
thanks yaed for suggesting use of compiler builtins
*/

template<typename T>
inline b32 sadd_overflow(T v1, T v2)
{
    using signed_type_in = typename std::make_signed_t<T>;
    auto sv1 = static_cast<signed_type_in>(v1);
    auto sv2 = static_cast<signed_type_in>(v2);

#ifdef _MSC_VER
	const auto ans = sv1 + sv2;
	return did_overflow(sv1, sv2, ans);  
#else
    return __builtin_add_overflow(sv1,sv2,&sv1);
#endif  
}


template<typename T>
inline b32 uadd_overflow(T v1, T v2)
{
    using unsigned_type_in = typename std::make_unsigned_t<T>;
    auto uv1 = static_cast<unsigned_type_in>(v1);
    auto uv2 = static_cast<unsigned_type_in>(v2);
    
#ifdef _MSC_VER
	const auto ans = uv1 + uv2;
	return ans < uv1;
#else
    return __builtin_add_overflow(uv1,uv2,&uv1);
#endif  
}


template<typename T>
inline b32 ssub_overflow(T v1,T v2)
{
    using signed_type_in = typename std::make_signed_t<T>;
    auto sv1 = static_cast<signed_type_in>(v1);
    auto sv2 = static_cast<signed_type_in>(v2);

#ifdef _MSC_VER
    const auto ans = sv1 - sv2;
    // negate 2nd operand so we can pretend
    // this is like an addition
    return did_overflow(sv1,~sv2, ans);
#else
    return __builtin_sub_overflow(sv1,sv2,&sv1);
#endif    
}


template<typename T>
inline b32 usub_overflow(T v1,T v2)
{
    using unsigned_type_in = typename std::make_unsigned_t<T>;
    auto uv1 = static_cast<unsigned_type_in>(v1);
    auto uv2 = static_cast<unsigned_type_in>(v2);
#ifdef _MSC_VER
    return uv1 < uv2;
#else
	// TODO: this needs to be inverted if we compile for ARM
    return __builtin_sub_overflow(uv1,uv2,&uv1);
#endif  
}


//https://stackoverflow.com/questions/42534749/signed-extension-from-24-bit-to-32-bit-in-c
template<typename T>
inline T sign_extend(T x, int b)
{
	T res = 1;
	res <<= b - 1;
	return (x ^ res) - res;
}

template<typename access_type>
inline void handle_write(void *buf, access_type v)
{
    memcpy(buf,&v,sizeof(access_type));
}

template<typename access_type>
inline access_type handle_read(const void *buf)
{
    access_type v;
    memcpy(&v,buf,sizeof(access_type));
    return v;
}

// sign extend types 
// NOTE: works even if input types are unsigned
template<typename OUT,typename IN>
inline OUT sign_extend_type(IN x)
{
    using signed_type_in = typename std::make_signed_t<IN>;
    const auto v = static_cast<signed_type_in>(x);

    using signed_type_out = typename std::make_signed_t<OUT>;
    return static_cast<OUT>(static_cast<signed_type_out>(v));
}

inline u64 max(u64 v1, u64 v2)
{
    return v1 > v2? v1 : v2;
}

inline u64 min(u64 v1, u64 v2)
{
    return v1 < v2? v1 : v2;
}


inline constexpr u64 bit_ceil(u64 v)
{
    u64 ans = 1;
    while(ans < v)
    {
        ans *= 2;
    }

    return ans;
}

static constexpr u8 U8_MAX = 0xff;
static constexpr u32 U8_RANGE = U8_MAX + 1;
static constexpr u16 U16_MAX = 0xff'ff;
static constexpr u32 U32_MAX = 0xffff'ffff;
static constexpr u64 U64_MAX = 0xffff'ffff'ffff'ffff;

static constexpr s8 S8_MIN = -(U8_MAX / 2);
static constexpr s8 S8_MAX = -S8_MIN;

static constexpr s16 S16_MIN = -(U16_MAX / 2);
static constexpr s16 S16_MAX = -S16_MIN;

static constexpr s32 S32_MIN = static_cast<s32>(-(U32_MAX / 2));
static constexpr s32 S32_MAX = -S32_MIN;

static constexpr s64 S64_MIN = static_cast<s64>(-(U64_MAX / 2));
static constexpr s64 S64_MAX = -S64_MIN;

static constexpr u32 BYTES_IN_KB = 1024;