#ifndef GFXAPP_CORE_INCLUDE_UTILS_HASH_HPP
#define GFXAPP_CORE_INCLUDE_UTILS_HASH_HPP

#include <functional>

#include <Graphics/Sampler.hpp>

// https://www.boost.org/doc/libs/1_43_0/doc/html/hash/reference.html#boost.hash_combine

using HashValue = size_t;

template <class T>
inline void hash_combine(HashValue& seed, const T& v)
{
	std::hash<T> h;
	seed ^= h(v) + 0x9e3779b9 + (seed << 6) + (seed >> 2);
}

template <class T>
class Hash;

template <>
struct Hash<Sampler>
{
	Hash<Sampler> (Sampler const& sampler)
	{
		value = 0;
		hash_combine(value, (int)sampler.desc.filtering.minFilter);
		hash_combine(value, (int)sampler.desc.filtering.magFilter);
		hash_combine(value, (int)sampler.desc.filtering.mipFilter);
		hash_combine(value, (int)sampler.desc.addressMode.U);
		hash_combine(value, (int)sampler.desc.addressMode.V);
		hash_combine(value, (int)sampler.desc.addressMode.W);
		hash_combine(value, sampler.desc.enableAnisotropy);
	}

	HashValue value = 0;
};

#endif  // GFXAPP_CORE_INCLUDE_UTILS_HASH_HPP
