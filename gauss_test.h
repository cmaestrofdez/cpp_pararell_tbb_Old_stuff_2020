// Copyright (C) 2025 cmf
// 
// This file is part of cpp_pararell_tbb_Old_stuff_2020.
// 
// cpp_pararell_tbb_Old_stuff_2020 is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// cpp_pararell_tbb_Old_stuff_2020 is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
// 
// You should have received a copy of the GNU General Public License
// along with cpp_pararell_tbb_Old_stuff_2020.  If not, see <https://www.gnu.org/licenses/>.


#pragma once
#include "gauss.h"

struct Ops {
	inline static
		void add(const  std::uint8_t* a, const  std::uint8_t* b, std::uint8_t* c) {
		__m256i mma = _mm256_loadu_epi8(a);
		__m256i mmb = _mm256_loadu_epi8(b);
		__m256i mmc = _mm256_adds_epi8(mma, mmb);

		//std::uint8_t d =  alignas(32)   std::uint8_t  data[nchars];; 
		_mm256_storeu_epi8(c, mmc);

	}
};
{
	const int nelements = 1024 * 1024;
	const int nchars = 254 / 8;
	struct data_a_512 {
		alignas(32)   std::uint8_t* data;;

	};
	data_a_512 srcdata;
	data_a_512 dstdata;
	srcdata.data = reinterpret_cast<std::uint8_t*>(_aligned_malloc(nelements * nchars, 32));
	dstdata.data = reinterpret_cast<std::uint8_t*>(_aligned_malloc(nelements * nchars, 32));
	std::memset(srcdata.data, 0x1, sizeof(std::uint8_t)* nchars* nelements);
	std::memset(dstdata.data, 0x0, sizeof(std::uint8_t)* nchars* nelements);

	//
	gaussfilter::mistd_timer tm;
	tm.start_time();
	for (size_t i = 0; i <= nelements / nchars; i++)
	{
		int ptroffsets = i * nchars;
		int endffsets = ptroffsets + i * nchars;
		//std::cout << ptroffsets << "\n";
		Ops::add(srcdata.data + ptroffsets, srcdata.data + endffsets, dstdata.data + ptroffsets);

	}
	tm.end_time();
	std::vector<std::uint8_t> dst(dstdata.data, dstdata.data + nelements);
	//std::cout << "\n";

	//Ops::add(sdata.data, adata.data, adata.data);;
	_aligned_free(srcdata.data);
	_aligned_free(dstdata.data);
	}

{
	const int nelements = 1024 * 1024;
	const int nchars = 254 / 8;
	struct data_a_512 {
		std::uint8_t* data;;

	};
	data_a_512 srcdata;
	data_a_512 dstdata;
	srcdata.data = reinterpret_cast<std::uint8_t*>(std::malloc(nelements * nchars));
	dstdata.data = reinterpret_cast<std::uint8_t*>(std::malloc(nelements * nchars));
	std::memset(srcdata.data, 0x1, sizeof(std::uint8_t) * nchars * nelements);
	std::memset(dstdata.data, 0x0, sizeof(std::uint8_t) * nchars * nelements);

	//
	gaussfilter::mistd_timer tm;
	tm.start_time();
	for (size_t i = 0; i < nelements * nchars; i++)
	{
		int ptroffsets = i;
		std::uint8_t a = *(srcdata.data + ptroffsets);
		std::uint8_t b = *(srcdata.data + ptroffsets);
		std::uint8_t* dstptr = (dstdata.data) + ptroffsets;
		*dstptr = a + b;
	}
	tm.end_time();
	std::vector<std::uint8_t> dst(dstdata.data, dstdata.data + nelements
		* nchars);
	//std::cout << "\n";

	//Ops::add(sdata.data, adata.data, adata.data);;
	std::free(srcdata.data);
	std::free(dstdata.data);
}