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

#include <iostream>
#include <Windows.h>
#include <assert.h>
#include <chrono>
#include < numeric >
#include < tuple >

#define TBB_PREVIEW_LOCAL_OBSERVER 1 
#include <tbb.h>


#define TBB_PREVIEW_FLOW_GRAPH_NODES 1
#define TBB_PREVIEW_FLOW_GRAPH_FEATURES 1

namespace examples {
	constexpr 
	unsigned long nextPow2(unsigned long v)
	{
		v--;
		v |= v >> 1;
		v |= v >> 2;
		v |= v >> 4;
		v |= v >> 8;
		v |= v >> 16;
		v++;
		return v;

	}
	template<typename T>
	inline std::tuple<int, int,int , std::vector<T>> load_image(const std::string &filaneme="Imageex.png") {
		int x, y, n;
		std::uint8_t* data = reinterpret_cast<std::uint8_t*>(stbi_load(filaneme.c_str(), &x, &y, &n, 0));

		std::vector<std::uint8_t>  src = { data, data + n * x * y };
		std::vector<T>  fsrc(n * x * y, T());
	
		std::transform(src.begin(), src.end(), fsrc.begin(), [](const auto& d) { 
			return T(std::uint8_t(d) / float(255.0)); 
		});
		return {x,y, n, fsrc };
	}
	inline void  store_image(int w, int h, int nchannels , std::vector<std::uint8_t>&& v) {
		stbi_write_png("Imageexdst.png", w, h, nchannels,reinterpret_cast<void*>(v.data()), w*nchannels);
	}
	inline void  store_image_s(const char *filename,  int w, int h, int nchannels, std::vector<std::uint8_t>&& v) {
		stbi_write_png(filename, w, h, nchannels, reinterpret_cast<void*>(v.data()), w * nchannels);
	}
	namespace graphs {
		//  tb puede hacerse con un binary  tree  usando tasks... como se puede hacer!?
	   // http://www.cs.ucr.edu/~nael/217-f15/lectures/217-lec11.pdf
		template<typename T>
		inline
			void ASSERT_TRANSPOSE(int w, const std::vector<T>& img_data, const std::vector<T>& outdata) {
			for (int iy = 0; iy < w; iy++) {
				for (int ix = 0; ix < w; ix++) {
					int id = iy * w + ix;
					int idT = ix * w + iy;
					assert(outdata[id] == img_data[idT]);

				}
			}
		}
		template<typename T>
		inline
			void ASSERT_PREFIX(std::vector<T>data, int w, int h  ) {
			for (unsigned int ih = 0; ih < h; ih++) {
				T r = data[ih * w + w - 1];
				assert(r == (float)w);
				std::cout << "";
			}
		};

		namespace prefixsum_alg {
			namespace detail{
				class inclusive_scan_type_ser {};
				class exclusive_scan_type_ser {};
				class inclusive_scan_type_par {};
				template <class P = tbb::auto_partitioner>
				class exclusive_scan_type_par {
				public:
					std::size_t _grain_size;
					P _particioner{ P{} };

				};
				template<class Type, class BinaryOperation>
				inline std::vector<int> prefixsum(int ib, int ie, BinaryOperation binop, int* data, Type);
				template<class BinaryOperation>
				inline std::vector<int> prefixsum_ser(int ib, int ie, int* data, BinaryOperation binop, inclusive_scan_type_ser) {
					std::vector<int> sumpref(ie - ib, 0);
					sumpref[0] = data[0];


					for (size_t i = 0; i < ie - 1; i++) {

						sumpref[i + 1] = binop(data[i + 1], sumpref[i]);
					}
					return sumpref;

				}
				template<class BinaryOperation>
				inline std::vector<int> prefixsum(int ib, int ie, int* data, BinaryOperation binop, inclusive_scan_type_ser) {
					std::vector<int> sumpref(ie - ib + 1, 0);
					sumpref[0] = 0;
					for (size_t i = 0; i < ie - 1; i++) {
						sumpref[i + 1] = binop(data[i], sumpref[i]);
					}
					return sumpref;
				}
				// usado para distintos allocators en el vector de entrada y salida
				template<  typename T, template<class, class > class Vector, class Allocator, class BinaryOperation, class P>
				inline std::vector<T, Allocator>   prefixsum(int ib, int ie, Vector<T, Allocator> data, BinaryOperation op, exclusive_scan_type_par<P>& p) {
					std::vector<T, Allocator> sumpref(ie - ib, T{});
					sumpref[0] = data[0];
					//tbb::tick_count t0 = tbb::tick_count::now();
					tbb::parallel_scan(tbb::blocked_range<int>(ib, ie, p._grain_size), 0, [&](const tbb::blocked_range<int>& r, T sum, bool is_final_scan) {

						T temp = sum;
						for (int i = r.begin(); i < r.end(); ++i) {
							temp = temp + data[i];
							if (is_final_scan)
								sumpref[i] = temp;
						}
						return temp;

						}, [](T   left, T right) {
							return left + right;
						}, p._particioner);
					/*	auto sec = (tbb::tick_count::now() - t0).seconds();
						std::cout << "	Test using grain_size " << p._grain_size << " " << sec << "seconds" << std::endl;*/
					return sumpref;

				}
				template<class BinaryOperation, typename T, class P>
				inline std::vector<T> prefixsum(int ib, int ie, T* data, BinaryOperation binop, exclusive_scan_type_par<P>& p) {
					std::vector<T> sumpref(ie - ib, T{});
					sumpref[0] = data[0];
					tbb::tick_count t0 = tbb::tick_count::now();
					tbb::parallel_scan(tbb::blocked_range<int>(ib, ie, p._grain_size), 0, [&](const tbb::blocked_range<int>& r, T sum, bool is_final_scan) {

						T temp = sum;
						for (int i = r.begin(); i < r.end(); ++i) {
							temp = temp + data[i];
							if (is_final_scan)
								sumpref[i] = temp;
						}
						return temp;

						}, [](T   left, T right) {
							return left + right;
						}, p._particioner);
				 	auto sec = (tbb::tick_count::now() - t0).seconds();
						std::cout << "	Test using grain_size " << p._grain_size << " " << sec << "seconds" << std::endl;
					return sumpref;

				}

				template<typename T>
				inline void TEST_prefixsum(int nelements) {
				 
					{
						tbb::task_scheduler_init init(4); // construye su task arena con soft_limit=slots =3; + main thread
						tbb::task_arena customarena(3);
						std::vector<T> sumpref(nelements, 0);

						std::iota(sumpref.begin(), sumpref.end(), 1);
						//std::vector<int> r = prefixsum(0, sumpref.size(), sumpref.data(), std::plus{}, exclusive_scan_type_par{});
						std::vector<T> r;
						for (int i : {64u, 1024u, 2048u, 4096u, 8192u, 16384u}) {
							r.clear();
							exclusive_scan_type_par<> info{std::size_t(i)};
							r = prefixsum(0u, sumpref.size(), sumpref.data(), std::plus{}, info);
							std::cout << "";

						}
					}
					if(0){

						std::vector<T> sumpref(nelements, 0);
						std::vector<T> sumpref_stl(nelements, 0);
						std::iota(sumpref.begin(), sumpref.end(), 1);


						tbb::tick_count t0 = tbb::tick_count::now();
						std::inclusive_scan(sumpref.begin(), sumpref.end(), sumpref_stl.begin());
						auto sec = (tbb::tick_count::now() - t0).seconds();
						std::cout << "	Test using std::inclusive_scan " << sec << "seconds" << std::endl;
						/*for (size_t i = 0; i < sumpref_stl.size(); i++)
						{
							assert(sumpref_stl[i] == r[i]);
						}*/
					}


				}


				template< class Vector >
				class  Msn {};
				template<  typename T, typename Allocator>
				class  Msn<std::vector<T, Allocator>> {
				public:
					using vector_t = typename  std::vector<T, Allocator>;
					int _n;
					int _start;
					int _end;
					vector_t  _ptr;
					Msn() = default;
					Msn(int n, int start, int end, vector_t   ptr) :_n(n), _start(start), _end(end), _ptr(ptr) {}
					Msn(const Msn& o) :_n(o._n), _start(o._start), _end(o._end), _ptr(o._ptr) {}

					/*Msn(const Msn&) = default;*/
					Msn& operator=(const Msn&) = default;
				};
			} // namespace internal









			template<typename T, class Allocator = std::allocator<T>>
			inline  std::vector<T,Allocator> prefixsum(int h ,int w ,const T * data  ) {

				using vector_t = std::vector<T, Allocator>;
				using namespace tbb;
				
				 using Msn = prefixsum_alg::detail::Msn<vector_t>;
			flow::graph g;
		/*	int h = 1024;
			int w = 1024;*/
			int line_current = 0;
			vector_t img_data_out(w* h,0);
			vector_t img_data(data, data + w*h);
			using iterator_img_out_t =typename std::vector<T>::iterator;
			using iterator_img_in_t = typename  std::vector<T>::iterator;
	 
			flow::source_node<Msn>init_node(g,[h, w, &line_current](Msn&i){
					if(line_current < h){
						i = Msn(
							line_current,
							line_current * w,
							(line_current + 1) * w,
							{}
						);
						line_current++;
						return true;
					}
					else {
						return false;
					}
			}, false);
			flow::function_node<Msn, Msn> fn_work_node(g, flow::unlimited, [&, img_data](Msn i){
				 
					
				vector_t sumpref(img_data.begin()+i._start, img_data.begin() + i._end);


				////std::iota(sumpref.begin(), sumpref.end(), 1);
				vector_t r;
				detail::exclusive_scan_type_par<> info{std::size_t(8192)};
				 //r = prefixsum(0u, sumpref.size(), sumpref.data(), std::plus{}, info);
				r = prefixsum(0u, sumpref.size(), sumpref, std::plus{}, info);
				i = Msn(i._n,i._start,i._end, r );
				return i;
				});
			
			flow::function_node<Msn, Msn> fn_merge_node(g, flow::unlimited, [&img_data_out ](Msn i) {
		 
				std::copy(i._ptr.begin(), i._ptr.end(), img_data_out.begin()+ i._start);
			 
				return i;
				
				});
			flow::make_edge(init_node, fn_work_node);
			flow::make_edge(fn_work_node, fn_merge_node);
			
			init_node.activate();
			g.wait_for_all();

			Msn msn;
			fn_merge_node.try_get(msn); 
	 
			return img_data_out;
			 
			}




			template<typename T>
			inline 
			void main_prefix_sum(int w, int h,const  std::vector<T> &src, std::vector<T> &dst) {
				//tbb::task_scheduler_init init(4); // construye su task arena con soft_limit=slots =3; + main thread
				//tbb::task_arena customarena(3); 
				  dst =  prefixsum(w, h, src.data()); 
				  /*hay qie pasar aqui el resultado al vector   
				  tengo que formarlizar las entradas
					tengo que hacer el sum area table!
					  prefix_sum();
					  transpose();
					  prefix_sum();*/
			}
			
			 
			
		} // namespace prefixsum



		namespace transposition_alg {
			namespace detail {
				template<typename T>
				struct cachelinewrap {
					alignas(std::hardware_destructive_interference_size) T data;
					cachelinewrap() = default;
					cachelinewrap(const T &t):data(t) {}
				};
				template<typename T>
				void transposition_serial_align_cache(int N, cachelinewrap<T>* A, cachelinewrap<T>* B) {
					for (size_t iy = 0; iy < N; iy++)
					{
						for (size_t ix = 0; ix < N; ix++)
						{
							B[ix * N + iy].data = A[iy * N + ix].data;
						}

					}
				}

				template<typename T>
				void transposition_serial(int N, T* A, T* B) {
					for (size_t iy = 0; iy < N; iy++)
					{
						for (size_t ix = 0; ix < N; ix++)
						{
							B[ix * N + iy] = A[iy * N + ix];
						}

					}
				}
			
				template<typename T>
				void transpose_by_range(std::size_t N, const T* A, T* B, tbb::blocked_range2d<int, int> r) {

					int  ie = r.rows().end(), je = r.cols().end();
					for (int i = r.rows().begin(); i < ie; ++i) {
						for (int j = r.cols().begin(); j < je; ++j) {
							B[j * N + i] =  A[i * N + j];
						}
					}
				}
				
				template<typename T>
				void transposition_cache_friendly_recursive(int N, int ib, int ie, int jb, int je, T* A, T* B, int gs) {
					int ilen = ie - ib;
					int jlen = je - jb;
					if (ilen > gs || jlen > gs) {
						if (ilen > jlen) {
							int imid = (ib + ie) / 2;
							transposition_cache_friendly_recursive(N, ib, imid, jb, je, A, B, gs);
							transposition_cache_friendly_recursive(N, imid, ie, jb, je, A, B, gs);
						}
						else {
							int imid = (jb + je) / 2;
							transposition_cache_friendly_recursive(N, ib, ie, jb, imid, A, B, gs);
							transposition_cache_friendly_recursive(N, ib, ie, imid, je, A, B, gs);

						}
					}
					else {
						for (size_t iy = ib; iy < ie; iy++)
						{
							for (size_t ix = jb; ix < je; ix++)
							{
								B[ix * N + iy] = A[iy * N + ix];
							}

						}

					}
				}
			

				template<typename T, typename P>
				void transposition_par(int N,const T* A, T* B, int GRAIN_SIZE, const P& p) {
					tbb::parallel_for(
						tbb::blocked_range2d<int, int>{(int)0, N, std::size_t(GRAIN_SIZE), (int)0, N, std::size_t(GRAIN_SIZE)},
						[&](const tbb::blocked_range2d<int, int>& r) {

							int ie = r.rows().end();
							int je = r.cols().end();

							for (size_t iy = r.rows().begin(); iy < ie; iy++)
							{
								for (size_t ix = r.cols().begin(); ix < je; ix++)
								{
									B[ix * N + iy] = A[iy * N + ix];
								}

							}
						}, p
					);

				}
				template<typename T, typename P>
				void transposition_par_affinity(int N, T* A, T* B, int GRAIN_SIZE,  P& p) {
					tbb::parallel_for(
						tbb::blocked_range2d<int, int>{(int)0, N, std::size_t(GRAIN_SIZE), (int)0, N, std::size_t(GRAIN_SIZE)},
						[&](const tbb::blocked_range2d<int, int>& r) {

							int ie = r.rows().end();
							int je = r.cols().end();

							for (size_t iy = r.rows().begin(); iy < ie; iy++)
							{
								for (size_t ix = r.cols().begin(); ix < je; ix++)
								{
									B[ix * N + iy] = A[iy * N + ix];
								}

							}
						}, p
					);

				}
				class split_left {};
				class split_right {};
				class split_none {};
				template<std::size_t N = 16>
				struct interval {

					const static std::size_t grain_size_subdivision = N;
					std::tuple<int, int> startend;
					using split_tup = std::tuple<int, int, int, int>;
					interval() = default;
					template<typename ...Args>
					interval(Args...args) :startend(std::forward<Args>(args)...) {}
					//interval(std::tuple<int, int>&& m) : startend(std::move(m)){}
					inline
						bool is_subdivisible()const {
						const  auto& [start, end] = startend;
						if ((end - start) <= grain_size_subdivision) {
							return false;
						}
						return true;
					}
					template<template<std::size_t>typename I>
					static  inline bool is_subdivisible(I<N> i) {
						const   auto& [start, end] = i.startend;
						if ((end - start) <= N) {
							return false;
						}
						return true;
					}


					template<class Split >
					decltype(auto) split(Split) {
						const  auto& [start, end] = startend;
						int mid = (end+1 - start) / 2 + start;
						return  std::make_tuple(start, mid-1, mid  , end);
					}
					template<  >
					decltype(auto)  split(split_left) {
						const  auto& [start, end] = startend;
						int mid = (end - start) / 2 - 1;
						return  std::make_tuple(start, mid);
					}

					template<  >
					decltype(auto) split(split_right) {
						const  auto& [start, end] = startend;
						int mid = (end - start) / 2 - 1;
						return  std::make_tuple(mid + 1, end);
					}


				};


				template<std::size_t M, std::size_t N  >
				struct interval2d {
					static   constexpr std::pair grain_size_subdivision = { M , N };
					using tuple_tile = std::tuple<int, int, int, int>;
					using tuple_quadtile = std::tuple<tuple_tile, tuple_tile, tuple_tile, tuple_tile>;
					// TOP_LEFT,TOP_RIGHT, BOTTOM_L,BOTTOM_R
					std::tuple<int, int, int, int>  startend;

					template<typename ...Args>
					constexpr   interval2d(Args ... args) :startend(std::forward<Args>(args)...) {}
					template<class Split >
					decltype(auto) split(Split) const {
						auto& [TL, TR, BL, BR] = startend;
						interval<N> y{TL, BL};
						interval<M> x{TR, BR };
						if (interval<N>::is_subdivisible(x) && interval<N>::is_subdivisible(y)) {
							const auto& [yls, yle, yrs, yre] = y.split(Split{});

							//
							//	{ xstart:0,ystart:0,xend : 1, yend :1 },
						//	{ 2, 0, 3, 1 },
						//

						//	 {2,2,3,3},
						// 
						//	 ////{0, 2,1, 3} //es 1k
							const auto& [xls, xle, xrs, xre] = x.split(Split{});
							// CLOCKWISE ORDER
							tuple_tile A = std::make_tuple(xls, yls, xle, yle);
							tuple_tile B = std::make_tuple(xrs, yls, xre, yle);
							tuple_tile C = std::make_tuple(xrs, yrs, xre, yre);
							tuple_tile D = std::make_tuple(xls, yrs, xle, yre);
							tuple_quadtile quad = std::make_tuple(A, B, C, D);
							return quad;

						}
					}
					inline
						bool is_subdivisible()const {
						auto& [TL, TR, BL, BR] = startend;
						interval<N> y{TL, BL};
						interval<M> x{TR, BR };
						return interval<N>::is_subdivisible(x) && interval<N>::is_subdivisible(y);
					}
					 operator tbb::blocked_range2d<int, int> ()const{
						 
						return tbb::blocked_range2d<int, int>(
							std::get<0>(startend), std::get<2>(startend), M , 
							std::get<1>(startend), std::get<3>(startend), N  
						);
					}
				};

				// este alg lo he sacado de pro tbb . facilita la comprension de lo que estoy haciendo
				// sirve para despomoner el dominio de manera que permita ajustarse al cache. obs. este l1 que tengo 
				// es de 48kb per 6 procs
				// descompone el dominio en   M, N partes  iguales.
				// por ejemplo :
				//     using interval_t = interval<GRAIN_SIZE>;
				//     std::vector<interval_t> q;
				//    q.push_back({ 0,1023 });
				//    habra tantos subdominios de tama�o grain_size
				//    esto sera metido en un source_node ira creando task para ir 
				//    haciendo la transpuesta
				template<std::size_t M, std::size_t N  >
				std::vector< interval2d<M, N>>  createRange2d(interval2d<M, N> t) {
					using interval2d_t = interval2d<M, N>;


					std::vector< interval2d_t> q;
					q.push_back(t);
					std::vector<interval2d_t> res{};
					while (!q.empty())
					{
						interval2d_t i = q.back();
						q.pop_back();
						if (!i.is_subdivisible()) {
							res.push_back(i);
							continue;
						}
						else {
							const auto& [A, B, C, D] = i.split(split_none{});
							q.push_back(D);
							q.push_back(C);
							q.push_back(B);
							q.push_back(A);
							 
						} 
					}

					return  res;
				}

				// lo mismo que la anterior. pero esta vez en 1d
				template<unsigned GRAIN_SIZE>
				std::vector<interval<GRAIN_SIZE>> createRange2d() {
					using interval_t = interval<GRAIN_SIZE>;
					std::vector<interval_t> q;
					q.push_back({ 0,1024 - 1 });
					std::vector<interval_t> res;
					while (!q.empty())
					{
						interval i = q.back();
						q.pop_back();
						if (!i.is_subdivisible()) {
							res.push_back(i);
							continue;
						}
						const auto& [ls, le, rs, re] = i.split(split_none{});
						q.push_back({ rs,re });
						q.push_back({ ls,le });
					}
					return res;

				}


			
				template<typename T, std::size_t M, std::size_t  N>
				class Msn {
				public:
					using interval2d_t = typename interval2d<M, M>;
					const static int blocksize = M*M;
					const static int blockwidth = M ;
					T* _a;
					T* _b;
					interval2d_t  _range;
					Msn():_a(nullptr), _b(nullptr) , _range({}) {}
					Msn(const Msn&o) :_range(o._range) {
						_a = new T[blocksize];
						_b = new T[blocksize];
						std::memcpy(_a, o._a, sizeof(T) * blocksize);
						std::memset(_b, 0x1, sizeof(T) * blocksize);
					}
					Msn(const interval2d_t &range):_range(range){}
					Msn(const interval2d_t& range, T* a, T* b) :_range(range), _a(a), _b(b)  {}
					~Msn() {};
				 
				};
				template<typename T>
				void extractArray(std::size_t N,  const T * img_in, T*img_out){
		 
					for (int i = 0; i < N; ++i) {
						for (int j = 0; j < N; ++j) {
							img_out[j * N + i] = img_in[i * N + j];
							//img_out[j * N + i] = 1;
						}
					}
					
				}
				template<typename T>
				void LoadArray(std::size_t N, std::size_t GRAIN_SIZE, int xbegin, int xend, int ybegin, int yend, const T* img_in, T* img_out) {
					// copia y tranfiere  el area   deda a img-out
					for (unsigned int i = ybegin; i <= yend; ++i) {
						for (unsigned int j = xbegin; j <= xend; ++j) {
							//img_out[i * N + j] += 1;// img_in[j * N + i];
							int id = (i -ybegin) * GRAIN_SIZE + (j - xbegin);
							img_out[id] = img_in[i * N + j];
						}
						//std::cout << " " << "\n";
					}

				}
				template<typename T>
				void storeArray(std::size_t N,   std::size_t GRAIN_SIZE, int xbegin,int xend, int ybegin, int yend, const T* img_in, T* img_out) {
				/*	std::cout   << "\n";
					std::cout << "\n";*/
					for (int i = ybegin; i <= yend; ++i) {
						for (int j = xbegin; j <= xend; ++j) { 
							int id = (i - ybegin) * GRAIN_SIZE + (j - xbegin);
							img_out[i * N + j] =  img_in[id];
						}
						//std::cout << " " << "\n";
					}

				}
				void TEST_intervale_subdivision_range() {



					const static int GRAIN_SIZE = 2;
					for (auto w : { 16,32,64,128, 256, 512,1024,2048 })
					{


						using interval2d_t = interval2d<GRAIN_SIZE, GRAIN_SIZE>;
						std::vector<interval2d_t> nranges = createRange2d(interval2d_t{ 0,0,w - 1,w - 1 });
						 
						const tbb::blocked_range2d<int, int>  b = interval2d_t{ 0,0,w - 1 ,w - 1 };
						using Message = typename Msn<int, GRAIN_SIZE, GRAIN_SIZE>;
						std::vector<int> img_in(w * w, 1);
						int* img_outptr = new int[w * w];
						std::memset(img_outptr, 0, sizeof(int) * w * w);
						for (size_t i = 0; i < nranges.size(); i++)
						{
							const tbb::blocked_range2d<int, int>  r = nranges[i];
							int  ib = r.rows().begin();
							int  ie = r.rows().end();
							int jb = r.cols().begin();
							int je = r.cols().end();
							//std::cout << " (" << r.rows().begin() << " " << ie << "),(" << r.cols().begin() << " " << r.cols().end() << ")" << "\n";
							storeArray(w,w, ib, ie, jb, je, img_in.data(), img_outptr);

						}

						std::vector<int> finalv = { img_outptr , img_outptr + w * w };
						int i = 0;
						for (auto a : finalv)
						{

							assert(a == 1);
							// std::cout << i << "\n";
							i++;
						}

					}

				}
				template<typename T, unsigned GRAINT_SIZE>
				void transposition_par_graph_v2(const T* matin, T* matout, int w) {
					const static int M = GRAINT_SIZE;
					const static int W = w;

					const int dump = M;

					using interval2d_t = interval2d<M, M>;
					std::vector<interval2d_t> nranges = createRange2d(interval2d_t{ 0,0,W - 1,W - 1 });
					const tbb::blocked_range2d<int, int>  b = interval2d_t{ 0,0,W - 1,W - 1 };
					using Message = Msn<T, M, M>;






					 

					T* img_outptr_task_e = new T[M * M];

					const int max_cnt = nranges.size();
					int   current_cnt = 0;
					tbb::flow::graph g;
					tbb::flow::source_node < Message > initial_node(g, [&](Message& payload) {
						if (current_cnt < max_cnt) {
							Message::blocksize;
							interval2d_t newwork = nranges[current_cnt];
							//payload = Message();
						   // transfiere el blocke a calcular a img_outptr
							T* img_outptr_task = new T[M * M];
							const tbb::blocked_range2d<int, int>  r = newwork;
							// 	extractArray(M, img_inptr, img_outptr_task);
							int  ib = r.rows().begin();
							int  ie = r.rows().end();
							int jb = r.cols().begin();
							int je = r.cols().end();
							LoadArray(W, M, ib, ie, jb, je, matin, img_outptr_task);
							payload = Message(newwork, img_outptr_task, nullptr);
							//std::vector<int> finalv = { img_outptr_task , img_outptr_task + M *M};

							current_cnt++;
							return true;
						}
						else {
							return false;
						}
						}, false);
					tbb::flow::function_node<Message, Message> transpose_node(g, tbb::flow::unlimited, [](const Message& payload) {
					/*	522.pdf
						tengo que hacer que esto 523.pdf*/
						
						tbb::parallel_for( tbb::blocked_range2d<int, int>(0, M, M, 0, M,M), [&]( tbb::blocked_range2d<int, int>& r) {
							const T* src_ptr = payload._a;

							int  ie = r.rows().end();
							int je = r.cols().end();
							for (size_t iy = 0; iy < M; iy++)
							{
								for (size_t ix = 0; ix < M; ix++)
								{
									//img_outptr_task[ix * M + iy] = src_ptr[iy * M + ix];
									//T iii = src_ptr[iy * M + ix];
									//T ii = iii + 1;
								}

							}
						});
						//std::vector<int> finalv = { img_outptr_task , img_outptr_task + M * M };
						//transpose_by_range(M, payload._a, img_outptr_task, r);
						//std::vector<int> finalv = { img_outptr_task , img_outptr_task + M * M }; 
						//return 	Message(payload._range, img_outptr_task, nullptr);
						 return 	Message(payload._range, payload._a, nullptr);

					});
					tbb::flow::function_node<Message, tbb::flow::continue_msg> merge_node_matrix(g, tbb::flow::unlimited, [&](const Message& payload) {
						const tbb::blocked_range2d<int, int>  r = payload._range;
						int  ib = r.rows().begin();
						int  ie = r.rows().end();
						int jb = r.cols().begin();
						int je = r.cols().end();

						//std::vector<int> finalva = { payload._a,  payload._a + M *M };
						//storeArray(W, M, jb, je, ib, ie, payload._a, matout);
						//std::vector<int> finalv = { img_outptr , img_outptr  + W*W };
						return tbb::flow::continue_msg{};
						});
					tbb::flow::make_edge(initial_node, transpose_node);
					tbb::flow::make_edge(transpose_node, merge_node_matrix);
					initial_node.activate(); 
					g.wait_for_all(); 
					return; 
				}
				template<typename T, unsigned GRAINT_SIZE>
				void transposition_par_graph_v1(const T* matin,T*matout,    int w ){
					
					
					const static int M = GRAINT_SIZE;
					const static int W = w;

					//const int dump = M;

					using interval2d_t = interval2d<M, M>;
					//primero dividimos el dominio por rangos que coinciden con bloques MxM interval2d<M, M>
					// usaremos un nodo source para enviar MxM mensajes a cada transpose_node.
					// usamos el LoadArray para a�adirlo. 
					//		1. tenemos que llamar a new()T() cada vez para hacer la transferencia.
					//		esta busqueda de recoursos es costosa. lo mejor seria hacer la allocation antes
					//		de empezar a hacer el grafo. suministrar el ptr e ir despazando el  ptr a medida
					//		que se va pidiendo mem para loadarray
					//		2. la cosa es que no entiendo muy bien como se pasa al siguiente nodo, aqui el transpose_node
					//		no se si por copy, o se hace un  move() NO Se. 
					//		observa que tengo que hacer 	class Msn {} en el constructor algo jodido. llamar dos veces al new
					//		y despues hacer copias. esto es una mierda buena! 
					//			std::memcpy(_a, o._a, sizeof(T) * blocksize);
					//			 std::memset(_b, 0x1, sizeof(T) * blocksize);
					// 
					// 
					// una vez que tenemos los datos en el transpose_node llamamos a un pfor para
					// que haga la transpoesta.
					// y depues hacemos el camino inverso: hacemos el store array en la memoria que tenemos preparada
					//		
					// el transpose node proporcionar un pfor para hacer la transpuesta de ese bloque.
					std::vector<interval2d_t> nranges = createRange2d(interval2d_t{ 0,0,W - 1,W- 1 });
			 
					using Message =  Msn<T, M, M>;

					
			
				
					

					//tbb::tick_count t0 = tbb::tick_count::now();
					 


					const int max_cnt = nranges.size();
					int   current_cnt = 0;
					tbb::flow::graph g;
					tbb::flow::source_node < Message > initial_node(g, [&](Message& payload) {
						if (current_cnt < max_cnt) {
							Message::blocksize;
							
							interval2d_t newwork = nranges[current_cnt]; 
							// transfiere el blocke a calcular a img_outptr
							T* img_outptr_task = new T[M * M];
							const tbb::blocked_range2d<int, int>  r = newwork;
						// 	extractArray(M, img_inptr, img_outptr_task);
							int  ib = r.rows().begin();
							int  ie = r.rows().end();
							int jb = r.cols().begin();
							int je = r.cols().end();
							 LoadArray(W, M,  ib, ie, jb, je, matin, img_outptr_task);
							 payload =  Message (newwork, img_outptr_task, nullptr);
							 //std::vector<int> finalv = { img_outptr_task , img_outptr_task + M *M};
							 
							current_cnt++;
							return true;
						}
						else {
							return false;
						} 
					}, false);
					tbb::flow::function_node<Message, Message> transpose_node(g, tbb::flow::unlimited, [](const Message& payload) { 
						const tbb::blocked_range2d<int, int>  r(0, M, 0, M); 
						T* img_outptr_task = new T[M * M]; 
						int  ie = r.rows().end();
						int je = r.cols().end();
					 	transpose_by_range(M, payload._a, img_outptr_task, r);
						//std::vector<int> finalv = { img_outptr_task , img_outptr_task + M * M }; 
						return 	Message(payload._range, img_outptr_task, nullptr);

						});
					tbb::flow::function_node<Message, tbb::flow::continue_msg> merge_node_matrix(g, tbb::flow::unlimited, [&](const Message& payload) {
						const tbb::blocked_range2d<int, int>  r = payload._range;
						int  ib = r.rows().begin();
						int  ie = r.rows().end();
						int jb = r.cols().begin();
						int je = r.cols().end();

						//std::vector<int> finalva = { payload._a,  payload._a + M *M };
						 storeArray(W, M, jb,je, ib, ie, payload._a, matout);
						//std::vector<int> finalv = { img_outptr , img_outptr  + W*W };
						return tbb::flow::continue_msg{};
						});
					tbb::flow::make_edge(initial_node, transpose_node);
					tbb::flow::make_edge(transpose_node, merge_node_matrix);
					initial_node.activate();
					
					g.wait_for_all();


					//auto sec = (tbb::tick_count::now() - t0).seconds();
					//std::cout << "Test using   transposition_par_graph_v1     TIME: " << sec << " seconds" << std::endl;

					/*if (0) {
						std::vector<int> finalv = { matout , matout + W * W };
						for (int iy = 0; iy < W; iy++) {
							for (int ix = 0; ix < W; ix++) {
								int id = iy * W + ix;
								int idT = ix * W + iy;
								assert(finalv[id] == matin[idT]);

							}
						}
					}*/
					
					return;
				
				}
			}// transposition_alg ::detail

			
	 
			template<typename TypeBase, class F, typename ...Args>
			decltype(auto) TEST_task(TypeBase, std::initializer_list<int> widths, std::initializer_list<int> heights, bool reqexec, F&& tasktest, Args&&... args) {
				assert(widths.size()==heights.size());
				if (!reqexec)return;
				for (size_t i = 0; i < widths.size(); i++)
				{
					int iw = *(widths.begin() + i);
					int ih = *(heights.begin() + i);
					TEST_task(TypeBase{}, iw, ih, reqexec, std::move(tasktest), std::forward<Args>(args)...);
				}
				 
			
			}

			template<typename TypeBase, class F, typename ...Args>
			decltype(auto) TEST_task(TypeBase, int w , int h , bool reqexec,   F&& tasktest, Args&&... args) {
 
				std::vector<TypeBase> img_data(w * h, 1); 
				std::iota(img_data.begin(), img_data.end(), TypeBase{1});
				std::vector <TypeBase> dataout(w * h, 0);
				if (!reqexec)return;

				if constexpr (std::is_invocable_v<F>) {
					std::cout << "std::is_invocable_v<F> " << "\n";

					// ( std::forward<F>(tasktest))(std::forward<Args>(args)...);
				}
				else if constexpr (!std::is_member_pointer_v<std::decay_t<F>>) {

					if  constexpr (sizeof ...(Args) != 0) {
						 
						(std::forward<F>(tasktest))(w, img_data, dataout, std::forward<Args>(args)...);

					}
					else {
						(std::forward<F>(tasktest))(w, img_data, dataout );
						//(std::forward<F>(tasktest))(  );
					}

				}

			}
			template<typename TypeBase, class TaskTest>
			void TEST_task_1(TypeBase, int w, int h, bool reqexec, TaskTest&&tasktest) { }
			void TEST_transposition( ) {
				const static int w = 8;
				const static int h = 8;
				const static  bool reqexe = true;
				  auto wlist = { 8, 16 , 32, 64};
				  auto hlist = { 8, 16 , 32, 64 };
				  auto  grainsize_list = { 8, 16 , 32, 64 };
				TEST_task(uint8_t{}, {8, 16}, { 8, 16 }, false, [](int w, std::vector<uint8_t> img_data, std::vector<uint8_t>  dataout, int d) {
					tbb::tick_count t0 = tbb::tick_count::now();
					transposition_alg::detail::transposition_serial(w, img_data.data(), dataout.data());  
					auto sec = (tbb::tick_count::now() - t0).seconds(); 
					std::cout << "Test using   transposition_serial     " << " GRAIN_SIZE " << " TIME: " << sec << " seconds" << std::endl;
					std::vector<int> finalv = { dataout.begin() , dataout.end() };
					for (int iy = 0; iy < w; iy++) {
						for (int ix = 0; ix < w; ix++) {
							int id = iy * w + ix;
							int idT = ix * w + iy;
							assert(finalv[id] == img_data[idT]);

						}
					}
				

					int haah = 1;
				} ,1 );

				TEST_task(uint16_t{}, { 8, 16 }, { 8, 16 }, false, [](int w, std::vector<uint16_t> img_data, std::vector<uint16_t>  dataout) {
					tbb::tick_count t0 = tbb::tick_count::now();
					transposition_alg::detail::transposition_serial(w, img_data.data(), dataout.data());
					auto sec = (tbb::tick_count::now() - t0).seconds();
					std::cout << "Test using   transposition_serial     " << " GRAIN_SIZE " << " TIME: " << sec << " seconds" << std::endl;

					std::vector<int> finalv = { dataout.begin() , dataout.end() };
					for (int iy = 0; iy < w; iy++) {
						for (int ix = 0; ix < w; ix++) {
							int id = iy * w + ix;
							int idT = ix * w + iy;
							assert(finalv[id] == img_data[idT]);

						}
					}
					int haah = 1;
					});

				TEST_task(int{}, { 8, 16 }, { 8, 16 }, false, [](int w, std::vector<int> img_data, std::vector<int>  dataout) {
					tbb::tick_count t0 = tbb::tick_count::now();
					transposition_alg::detail::transposition_serial(w, img_data.data(), dataout.data());
					auto sec = (tbb::tick_count::now() - t0).seconds();
					std::cout << "Test using   transposition_serial     " << " GRAIN_SIZE " << " TIME: " << sec << " seconds" << std::endl;
					
					std::vector<int> finalv = { dataout.begin() , dataout.end() };
					for (int iy = 0; iy < w; iy++) {
						for (int ix = 0; ix < w; ix++) {
							int id = iy * w + ix;
							int idT = ix * w + iy;
							assert(finalv[id] == img_data[idT]);

						}
					}
					int haah = 1;
					});

			///*	using cache_int = transposition_alg::detail::cachelinewrap<uint8_t>;
			//	static_assert(sizeof(cache_int) == std::hardware_destructive_interference_size);
			//	TEST_task(cache_int{}, w, h, reqexe, [](int w, std::vector<cache_int> img_data, std::vector<cache_int>  dataout) {
			//		tbb::tick_count t0 = tbb::tick_count::now();
			//		transposition_alg::detail::transposition_serial_align_cache(w, img_data.data(), dataout.data());
			//		auto sec = (tbb::tick_count::now() - t0).seconds();
			//		std::cout << "Test using   transposition_serial     " << " GRAIN_SIZE " << " TIME: " << sec << " seconds" << std::endl;
			//		});*/

				TEST_task(int{}, w, h, false, [](int w, std::vector<int> img_data, std::vector<int>  dataout ) {
					for (int gs : {32u }) {
						tbb::tick_count t0 = tbb::tick_count::now();
					 	transposition_alg::detail::transposition_cache_friendly_recursive(w, 0, w, 0, h, img_data.data(), dataout.data(), gs);
						auto sec = (tbb::tick_count::now() - t0).seconds();
						std::cout << "Test using   transposition_serial     " << " GRAIN_SIZE " << " TIME: " << sec << " seconds" << std::endl;

						std::vector<int> finalv = { dataout.begin() , dataout.end() };
						for (int iy = 0; iy < w; iy++) {
							for (int ix = 0; ix < w; ix++) {
								int id = iy * w + ix;
								int idT = ix * w + iy;
								assert(finalv[id] == img_data[idT]);

							}
						}
						int haah = 1;
					}
					
				} );

				TEST_task(int{}, w, h, false, [](int w, std::vector<int> img_data, std::vector<int>  dataout  ) {
						for (int gs : {32u }) {
							tbb::tick_count t0 = tbb::tick_count::now();
							transposition_alg::detail::transposition_par(w, img_data.data(), dataout.data(), gs, tbb::auto_partitioner{});
							auto sec = (tbb::tick_count::now() - t0).seconds();
							std::cout << "int Test using   tbb::auto_partitioner{}     " << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;
							std::cout << "\n";
							std::vector<int> finalv = { dataout.begin() , dataout.end() };
							for (int iy = 0; iy < w; iy++) {
								for (int ix = 0; ix < w; ix++) {
									int id = iy * w + ix;
									int idT = ix * w + iy;
									assert(finalv[id] == img_data[idT]);

								}
							}
							int haah = 1;
						}

					}  );

				TEST_task(uint8_t{}, wlist, hlist, false, [](int w, std::vector<uint8_t> img_data, std::vector<uint8_t>  dataout ) {
					for (int gs : {32u }) {
						tbb::tick_count t0 = tbb::tick_count::now();
						transposition_alg::detail::transposition_par(w, img_data.data(), dataout.data(), gs, tbb::auto_partitioner{});
						auto sec = (tbb::tick_count::now() - t0).seconds();
						std::cout << "u8 Test using   tbb::auto_partitioner{}     " << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;
						std::cout << "\n";
						std::vector<int> finalv = { dataout.begin() , dataout.end() };
						for (int iy = 0; iy < w; iy++) {
							for (int ix = 0; ix < w; ix++) {
								int id = iy * w + ix;
								int idT = ix * w + iy;
								assert(finalv[id] == img_data[idT]);

							}
						}
						int haah = 1;
					}

					} );
				TEST_task(float{}, wlist,  hlist, true, [&grainsize_list](int w, std::vector<float> img_data, std::vector<float>  dataout ) {
					for (int gs :  grainsize_list) {
						tbb::tick_count t0 = tbb::tick_count::now();
						transposition_alg::detail::transposition_par(w, img_data.data(), dataout.data(), gs, tbb::auto_partitioner{});
						auto sec = (tbb::tick_count::now() - t0).seconds();
						std::cout << "float Test using   tbb::auto_partitioner{}     " << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;
						std::cout << "\n";
						std::vector<int> finalv = { dataout.begin() , dataout.end() };
						for (int iy = 0; iy < w; iy++) {
							for (int ix = 0; ix < w; ix++) {
								int id = iy * w + ix;
								int idT = ix * w + iy;
								assert(finalv[id] == img_data[idT]);

							}
						}
						 
					}

				} );



				TEST_task(uint8_t{}, wlist, hlist, false, [](int w, std::vector<uint8_t> img_data, std::vector<uint8_t>  dataout ) {
					tbb::affinity_partitioner aff_par;
					int gs = 32;
					for (size_t i = 0; i < 4; i++)
					{
						tbb::tick_count t0 = tbb::tick_count::now();

						transposition_alg::detail::transposition_par_affinity(w, img_data.data(), dataout.data(), gs, aff_par);
						auto sec = (tbb::tick_count::now() - t0).seconds();
						std::cout << "u8 iteratrion : " << i << " Test using   tbb::affinity_partitioner uint8_t     " << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;

						std::vector<int> finalv = { dataout.begin() , dataout.end() };
						for (int iy = 0; iy < w; iy++) {
							for (int ix = 0; ix < w; ix++) {
								int id = iy * w + ix;
								int idT = ix * w + iy;
								assert(finalv[id] == img_data[idT]);

							}
						}
						int haah = 1;

					}
				});

			// 
				TEST_task(float{}, w, h, false, [](int w, std::vector<float> img_data, std::vector<float>  dataout ) {
					tbb::affinity_partitioner aff_par;
					int gs = 32;
					for (size_t i = 0; i < 4; i++)
					{
						tbb::tick_count t0 = tbb::tick_count::now();

						transposition_alg::detail::transposition_par_affinity(w, img_data.data(), dataout.data(), gs, aff_par);
						auto sec = (tbb::tick_count::now() - t0).seconds();
						std::cout << "float iteratrion : " << i << " Test using   tbb::affinity_partitioner uint8_t     " << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;


						std::vector<int> finalv = { dataout.begin() , dataout.end() };
						for (int iy = 0; iy < w; iy++) {
							for (int ix = 0; ix < w; ix++) {
								int id = iy * w + ix;
								int idT = ix * w + iy;
								assert(finalv[id] == img_data[idT]);

							}
						}
						int haah = 1;
					}
					} );
				TEST_task(int{}, {256, 512}, {256, 512}, false, [](int w, std::vector<int> img_data, std::vector<int>  dataout) {
					tbb::affinity_partitioner aff_par;
					tbb::tick_count t0 = tbb::tick_count::now();
					int gs = 32;
					 	transposition_alg::detail::transposition_par_graph_v1<int, 256>(img_data.data(), dataout.data(), w);
						auto sec = (tbb::tick_count::now() - t0).seconds();

						std::cout << "iteratrion : " <<  " Test using   tbb::affinity_partitioner uint8_t     " << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;
						std::vector<int> finalv = { dataout.begin() , dataout.end() };
						for (int iy = 0; iy < w; iy++) {
							for (int ix = 0; ix < w; ix++) {
								int id = iy * w + ix;
								int idT = ix * w + iy;
								assert(finalv[id] == img_data[idT]);

							}
						}
						int haah = 1;
					} );


		 
		 

				std::cout << "\n"; 
			}

			/*
				estos son los algs para la transoposicion.
				la entrada debe ser uhn vector de iguales dimensiones. nxn(espero hacer un resampling alg para hacer que la entrada sea siempre asi ).
				hay varios tipos:
					1.serial : std forma, cambiar los indices. y transladar los datos de un vect a otro vect.
					2. serial_alg_type: 
						no es bueno(a pesar de que podria haberlo sido. :-D).
						se trata de ajustar la linea de cache para cada px. el problema estara en que hay demasidados accesos y al 
						usar los procs  el cache de los procs tienden a hacer muchos miss y muchos evits cuando el los threads son ejecuatados
						en ese procesador(eso creo)
						sera un problema de afinidad? quizas. hay que obligar al que tbb asigne los mismos worker-threads a los mismos proc-caches(L1,L2)
						pero esto en windows OS no es posible...tbb no lo puede hacer. 
						otra razon por la que creo que no va bien es porque al estar alineado a la linea de cache , creo que 
						enseguida se llena el cache y eso hace que haya bastante trafico entre l1,l2 muchos evict...puede ser

						

				transposition_par_affinity_t :para intentar hacer que las cargas de trabajos sean asociados a los mismos procs-L1-L2 uso affinty. de tbb.
				pero esto no parece ir bien. tbb::affinity es un  planificador con estado de modo que para dividir el rango necesita recopilar 
				info de varias iteraciones. aqui no me vale de mucho. 
				transposition_cache_friendly_recursive_t: es bueno. es facil y simple. la ventaja que explota es ajustar el tama�o de bloque sobre l
				el que aplica la function transpose al mejor tama�o de cache
				transposition_par_t :tb es bueno. divide el rango de tbb usando el grain size (me da buenos resultados para 8192. encaja bien en ek L1 . l1=48k)
									 usa el pfor directamente.

				 transposition_par_graph_v1_type y  transposition_par_graph_v2_type

			*/
			class transposition_par_affinity_t{};
			class transposition_par_graph_v2_type {};
			class transposition_par_graph_v1_type{}; 
			class transposition_serial_align_cache_t {};
			class transposition_serial_t {};
			class transposition_par_t {};
			class transposition_cache_friendly_recursive_t {};
			class transpose_by_range_t {};

			template<typename T>
			void main_tranposition(int w, int  h, const std::vector<T>& src, std::vector<T>& dst, transposition_par_graph_v2_type) {
				transposition_alg::detail::transposition_par_graph_v2<T, 256>(src.data(), dst.data(), w);
			}
			template<typename T>
			void main_tranposition(int w, int  h,const std::vector<T> &src, std::vector<T>& dst, transposition_par_graph_v1_type) {
				transposition_alg::detail::transposition_par_graph_v1<T, 256>(src.data(), dst.data(), w);
			}
			template<typename T>
			void main_tranposition(int w, int  h, const std::vector<T> src, std::vector<T>& dst, transpose_by_range_t) {
				// transposition_alg::detail::transposition_cache_friendly_recursive(w, 0, w, 0, w, src.data(), dst.data(), 32);
			}
			template<typename T>
			void main_tranposition(int w, int  h, std::vector<T> src, std::vector<T>& dst, transposition_cache_friendly_recursive_t) {
				transposition_alg::detail::transposition_cache_friendly_recursive(w, 0, w, 0, w, src.data(), dst.data(), 32);
			}
			template<typename T>
			void main_tranposition(int w , int  h , std::vector<T> src, std::vector<T> &dst, transposition_serial_t) {
				transposition_alg::detail::transposition_serial(w, src.data(), dst.data());
				
			}
			template<typename T>
			void main_tranposition(int w, int  h, std::vector<T> src, std::vector<T> &dst, transposition_par_affinity_t) {
				tbb::affinity_partitioner aff_par; 
				transposition_alg::detail::transposition_par_affinity(w, src.data(), dst.data(), 32, aff_par);
				 
			}
			template<typename T>
			void main_tranposition(int w, int  h, std::vector<T> src, std::vector<T> &dst, transposition_par_t) { 
				transposition_alg::detail::transposition_par(w, src.data(), dst.data(), 32, tbb::auto_partitioner{}); 
			}
			template <class Type>
			void main_tranposition(){
				int w = 512;
				int h = 512;
				 
				std::vector<float> img_data(w * h, 1);
				std::iota(img_data.begin(), img_data.end(), 1);
				std::vector<float> img_data_1(w * h, 0);
				 main_tranposition(w, h, img_data , img_data_1 , transposition_par_t{});
			   
				examples::graphs::ASSERT_TRANSPOSE(w, img_data, img_data_1);
				std::cout << "\n";
			}
		} 



		namespace medianfilter {
			 
			namespace detail {
				template<class T  >
				using pos_t = std::tuple<T,T>;

				using position_t =pos_t<std::int32_t>;
				template<class T>
				inline
				constexpr const pos_t<T>&  std_clamp(const pos_t<T>& v, const pos_t<T>& lo, const pos_t<T>& hi) { 
					return { std::clamp(std::get<0>(v), std::get<0>(lo), std::get<0>(hi)),std::clamp(std::get<1>(v), std::get<1>(lo), std::get<1>(hi))  };
				};
				template<typename T>
				auto extract_windowframe (const T* table,  const position_t& pinterest, const position_t& windowSize, std::tuple<std::int32_t, std::int32_t, std::int32_t, std::int32_t> tablesize, const T& DefaultValue = T{1}) {
					const auto& [xmin, xmax, ymin, ymax] = tablesize;
					std::size_t width = xmax - xmin ;
					const auto& [xwindow, ywindow] = windowSize;
					const auto& [xcurrent, ycurrent] = pinterest;
					std::int32_t ydif = (ycurrent + ywindow) -  (ycurrent - ywindow) + 1;
					std::int32_t xdif = (xcurrent + xwindow)-	(xcurrent - xwindow) + 1;
					std::vector<T> frame(xdif * ydif , 0);
					std::int32_t bucket = 0;
					 
					for (std::int32_t iy = ycurrent - ywindow; iy <=ycurrent + ywindow; iy++)
					{
						for (std::int32_t ix = xcurrent - xwindow; ix <= xcurrent + xwindow; ix++)
						{
							if (ix < 0 || iy < 0 || ix>xmax-1 || iy>ymax-1) {
								frame[bucket++] = DefaultValue;
								continue;
							} 
							std::int32_t offset = iy * width + ix;
							frame[bucket++] =  table[offset];
						}
					}
					std::sort(frame.begin(), frame.end());
					std::int32_t mid = bucket / 2;
					return frame[bucket / 2];
					 
				};
				/*
					este metodo corresponde a la forma standard para el calculo de median filter.
					consiste en hacer loads para los px que estan en los alredores del px de interes.
					la cantidad de loads viene determinada por el window size. 
					cada px de interes mete en un vector estos px`s : los ordena con un std::sort y 
					posteriormente extrae el "punto medio" del vector : ese sera nuestro px que sera almacendado
					en el vector de salida.
					es intensivo respecto a los loads. especialemente cuando la ventana es muy grande. cuando es
					mas de 5x5 requiere 25 loads por pixel. cuando hay 1024x1024 pixels la cosa es bastante grande.
					la solucion es usar el alg  de prefix+ transopose donde el window size no cambia el numero de
					loads, que se mantinen constante

					
				*/
				template<typename T>
				inline
				void medianfilter_trueground(const T* table, T*dst_ptr, std::tuple<std::int32_t, std::int32_t > windowSize, /*[xmin, xmax, ymin, ymax]*/ std::tuple<std::int32_t, std::int32_t, std::int32_t, std::int32_t> tablesize) {
					const auto& [xmin, xmax, ymin, ymax] = tablesize;
					//position_t pos = std_clamp(position_t{10,10}, position_t{xmin, ymin}, position_t{xmax, ymax});
					std::size_t width = xmax - xmin  ;
					for (std::int32_t iy = ymin; iy < ymax; iy++)
					{
						for (std::int32_t ix = xmin; ix < xmax; ix++)
						{
							std::int32_t offset = iy * width + ix;
							if (offset==15) {
								//std::cout << "\n";
							}
							
							const T& res = extract_windowframe(table, position_t{ ix,iy }, windowSize, tablesize);
							
							 //std::cout << ix << " " << iy << " "<< offset<<" "<<  res << "\n";
							 dst_ptr[offset] = res;
						 
							 
						}

					}

					return;
					//std::clamp(position_t{ 0,0 }, position_t{ 0,0 }, tablesize, [](const position_t& a, const position_t& b) {return true; });
				}
				template<typename T, class P = tbb::auto_partitioner>
				inline
				void medianfilter_par_naive(
						const T* table, 
						T* dst_ptr, 
						std::tuple<std::int32_t, std::int32_t > windowSize, 
						/*[xmin, xmax, ymin, ymax]*/ std::tuple<std::int32_t, std::int32_t, std::int32_t, std::int32_t> tablesize, 
						std::size_t grain_size
					) {
					const auto& [xmin, xmax, ymin, ymax] = tablesize;
					std::size_t width = xmax - xmin  ;
					tbb::parallel_for(tbb::blocked_range2d<int, int>(xmin,xmax, std::size_t(grain_size),xmin, ymax, std::size_t(grain_size)), [&](const tbb::blocked_range2d<int, int>&r) {
						int ie = r.rows().end();
						int je = r.cols().end();
						for (size_t iy = r.rows().begin(); iy < ie; iy++)
						{
							for (size_t ix = r.cols().begin(); ix < je; ix++)
							{
								 const T& res = extract_windowframe(table, position_t{ ix,iy }, windowSize, tablesize);
								std::int32_t offset = iy * width + ix; 
								 dst_ptr[offset] = res;
							}

						}

					});
				}




				/*
				una vez calculado las ops 
					prefix(data)
					transpo(data)
					prefix(data)
				con el resultado ya se puede hacer el paso final:
					el filtro.
					este alg es mmejor cuando se quiere aumentar el tama�o de la ventana de filtro pues no se requiere 
					cargar los datos que estan alrededor del px de interes. si tenemos un window size de 5x5 tendriamos 
					que hacer 25 loads. en cambio que este alg solo tendremos que hacer 4. lo mismo que si el window es 3x3 o 32x32!
				entonces  la desventaja es el precalculo. que requiere reduccion, suma prefija transpuesta y suma prefija.

				*/
				template<typename T>
				const T& extract_windowframe_sumarea_table(const T* table, const position_t& pinterest, const position_t& windowSize, std::tuple<std::int32_t, std::int32_t, std::int32_t, std::int32_t> tablesize, const T& DefaultValue = T{ 1 }) {
					const auto& [xmin, xmax, ymin, ymax] = tablesize;
					std::size_t width = xmax - xmin;
					const auto& [xwindow, ywindow] = windowSize;
					float  windowAreaSize = (xwindow*2+ 1) * (ywindow*2+1) ;
					const auto& [xcurrent, ycurrent] = pinterest;

					auto get_val = [&width,xmax, ymax,table, DefaultValue](const std::tuple<int32_t, int32_t>&px) ->const T&{
						const auto& [ix, iy] = px;
						if (ix < 0 || iy < 0 || ix>xmax - 1 || iy>ymax - 1) {
							return  DefaultValue;
						}
						std::int32_t offset = iy * width + ix;
					 
						return table[offset];
					};

					/*
						A --- B
						|  px |  
						C --- D
						donde xwindow es el radio sin contar con el centro. por ejemplo. windows={1,1}, sera tendra una ventana de 3x3
					*/
					//std::vector<position_t> pos{{-xwindow - 1, -ywindow - 1 }, { +xwindow,  +ywindow }, { -xwindow - 1 ,  ywindow }, { +xwindow , -xwindow - 1 }};
					const T&  A =  get_val({ xcurrent -xwindow- 1 , ycurrent -ywindow- 1 });
					const T& D = get_val({ xcurrent  + xwindow  , ycurrent + ywindow  });
					const T& C = get_val({ xcurrent - xwindow -    1 , ycurrent + ywindow });
					const T&  B = get_val({ xcurrent  + xwindow , ycurrent - xwindow -  1 });
					const T& f = (A + D - C - B) / windowAreaSize;

					return f;
					

	 
				
				}
				template<typename T>
				inline
					void medianfilter_par_sum_area_table(
						const T* table,
						T* dst_ptr,
						std::tuple<std::int32_t, std::int32_t > windowSize,
						/*[xmin, xmax, ymin, ymax]*/ std::tuple<std::int32_t, std::int32_t, std::int32_t, std::int32_t> tablesize,
						std::size_t grain_size){
					const auto& [xmin, xmax, ymin, ymax] = tablesize;
					const auto& [xwindow, ywindow] = windowSize;
					for (int iy = ywindow+1; iy < ymax - ywindow; iy++) {
						for (int ix = xwindow + 1; ix < xmax - xwindow; ix++) {
						 
							const T& f = extract_windowframe_sumarea_table(table, { ix,iy }, windowSize, tablesize);
							std::cout << f<<"\n";
						}
					}
					
					/*const T& f0 =	extract_windowframe_sumarea_table(table, { 2,2 }, windowSize, tablesize);
					const T& f1 = extract_windowframe_sumarea_table(table, { 3,2 }, windowSize, tablesize);
					const T& f2 = extract_windowframe_sumarea_table(table, { 4,2 }, windowSize, tablesize);
					const T& f3 = extract_windowframe_sumarea_table(table, { 2,3 }, windowSize, tablesize);
					const T& f4 = extract_windowframe_sumarea_table(table, { 3,3 }, windowSize, tablesize);
					const T& f5 = extract_windowframe_sumarea_table(table, { 4,3 }, windowSize, tablesize);
					const T& f6 = extract_windowframe_sumarea_table(table, { 2,4 }, windowSize, tablesize);
					const T& f7 = extract_windowframe_sumarea_table(table, { 3,4 }, windowSize, tablesize);*/
					const T& f8 = extract_windowframe_sumarea_table(table, { 3,3 }, windowSize, tablesize);
					const T& f  = extract_windowframe_sumarea_table(table, { 2,2 }, windowSize, tablesize);
					std::cout << "\n";
				}
			}
			template<typename T>
			inline void TEST_medianfilter(const T* table) {
			
			 
			
			
				using data_t = float;
				int w = 1024;
				int h = 1024;
				std::vector<data_t> dst0(w * h);
				std::vector<data_t> dst1(w * h);
				double  sec_rer = 0;
				{
				
					std::vector<data_t> _table(w * h);
					std::vector<data_t> dst(w * h);
					std::iota(_table.begin(), _table.end(), 0);
					tbb::tick_count t0 = tbb::tick_count::now();
					detail::medianfilter_trueground(_table.data(), dst0.data(), { 1,1 }, { 0,w,0,h });
					sec_rer= (tbb::tick_count::now() - t0).seconds();
					std::cout << "	Test using std::inclusive_scan " << sec_rer << "seconds" << std::endl;
				}
				{
					 
					std::vector<data_t> _table(w * h);
				
					std::iota(_table.begin(), _table.end(), 0);
					tbb::tick_count t0 = tbb::tick_count::now();
					detail::medianfilter_par_naive(_table.data(), dst1.data(), { 1,1 }, { 0,w,0,h }, 256*2);
					auto sec = (tbb::tick_count::now() - t0).seconds();
					std::cout << "	medianfilter_par_naive " << sec << "seconds" <<" ratio "<< sec_rer/sec << std::endl;
				}
				//puedo pensar en decomponner el dominio haciendo task . da igual si sale bien... lo que importa es que salga y conozcas el api
				for (size_t i = 0; i < dst1.size(); i++)
				{
					assert(dst0[i] == dst1[i]);
				}
				return;
			}
		}
		
		inline
		void main_sumatable() {
			
			 
		 
			if (0) {
				for (int i : {64u, 1024u, 2048u, 4096u, 8192u, 16384u, 262144u}) {
					std::cout << "NUM ELEMENTS " << i << "\n";
				std::cout << "type uint8_t"  << "\n";
				graphs::prefixsum_alg::detail::TEST_prefixsum<uint8_t>(i);
				std::cout << "type uint16_t" << "\n";
				graphs::prefixsum_alg::detail::TEST_prefixsum<uint16_t>(i);
				std::cout << "type uint32_t" << "\n";
				graphs::prefixsum_alg::detail::TEST_prefixsum<uint32_t>(i);
				std::cout << "type uint64_t" << "\n";
				graphs::prefixsum_alg::detail::TEST_prefixsum<uint64_t>(i);
				std::cout << "type float" << "\n";
				graphs::prefixsum_alg::detail::TEST_prefixsum<float>(i);
				std::cout << "type double" << "\n";
				graphs::prefixsum_alg::detail::TEST_prefixsum<double>(i);

				}
			}
			
			if (0) {
				transposition_alg::TEST_transposition();
			 }

			if (0) {


				 
				 

				/*int* iptr = sm.get(); */

				for (int i : {64u, 1024u, 2048u }) {
					
					std::vector<float> img_data(i * i, 1);
					std::vector out = prefixsum_alg::prefixsum(i, i, img_data.data());
					
					ASSERT_PREFIX(out, i, i);
				}



				std::cout << "";
			}

			if (1) {
				int w = 4;
				int h = 4;
				int gs = 4;
				std::vector<float> img_data(w * h,1);
				std::vector<float> img_data_1(w * h, 1);
				std::vector<float> dataout  = prefixsum_alg::prefixsum(w, h, img_data.data());
				ASSERT_PREFIX(dataout, w, h);
				transposition_alg::detail::transposition_par(w, dataout.data(), img_data_1.data(), gs, tbb::auto_partitioner{});
				ASSERT_TRANSPOSE(w, img_data_1, dataout); 
				/*std::memset(img_data.data(), 0x0, sizeof(float) * img_data.size());*/
				std::vector<float> table = prefixsum_alg::prefixsum(w, h, img_data_1.data());
				std::cout << "";
				
			}
			std::unique_ptr<int[]> data = std::make_unique<int[]>(32);
			medianfilter::TEST_medianfilter(data.get());
			

			
			return;
		}

	}
	 
	class median_filter_naive_t {};
	class median_filter_par_naive_clx_t{};
	class median_filter_par_with_sum_area_table_t{};
	template<typename T>
	void main_median_filter(int w, int h ,const  std::vector<T>&src, std::vector<T>dst, median_filter_naive_t) {
		tbb::tick_count t0 = tbb::tick_count::now();
		examples::graphs::medianfilter::detail::medianfilter_trueground(src.data(), dst.data(), { 1,1 }, { 0,w,0,h });
		double sec_rer = (tbb::tick_count::now() - t0).seconds();
		std::cout << "	Test using std::inclusive_scan " << sec_rer << "seconds" << std::endl;
		std::cout << "";
	}
	template<typename T>
	void main_median_filter(int w, int h, const  std::vector<T>&src, std::vector<T>dst, median_filter_par_naive_clx_t) {
		tbb::tick_count t0 = tbb::tick_count::now();
		examples::graphs::medianfilter::detail::medianfilter_par_naive(src.data(), dst.data(), { 1,1 }, { 0,w,0,h }, 256 * 2);
		auto sec = (tbb::tick_count::now() - t0).seconds();
		std::cout << "	medianfilter_par_naive " << sec << "seconds" << " ratio " << sec / sec << std::endl;
	}
	template<typename T>
	void main_median_filter(int w, int h, const  std::vector<T>& src_sumarea_table, std::vector<T>dst, median_filter_par_with_sum_area_table_t) {
		tbb::tick_count t0 = tbb::tick_count::now();
		examples::graphs::medianfilter::detail::medianfilter_par_sum_area_table(src_sumarea_table.data(), dst.data(), { 2,2 }, { 0,w,0,h }, 256 * 2);
		auto sec = (tbb::tick_count::now() - t0).seconds();
		std::cout << "	medianfilter_par_naive " << sec << "seconds" << " ratio " << sec / sec << std::endl;
	}

	template<class Type >
	void median_filter( ){
		int w = 32;
		int h = 32;
		int gs = 4;
		std::vector<float> img_data(w * h, 1);
		std::vector<float> img_data_1(w * h, 1);
		main_median_filter(w, h, img_data, img_data_1, Type{});


		/*int w = 32;
		int h = 32;
		int gs = 4;
		std::vector<float> img_data(w * h, 1);
		std::vector<float> img_data_1(w * h, 1);
		if constexpr (Type == median_filter_naive) {

		}*/
		/*main_median_filter(w, h, img_data, img_data_1, median_filter_naive{});
		main_median_filter(w, h, img_data, img_data_1, median_filter_par_naive_clx{});*/
	}
	
	/*static int stbi__start_write_file(stbi__write_context* s, const char* filename)
	{
		FILE* f;
#ifdef _MSC_VER
		fopen_s(&f, filename, "wb");
#else
		f = fopen(filename, "wb");
#endif
		stbi__start_write_callbacks(s, stbi__stdio_write, (void*)f);
		return f != NULL;
	}*/

	inline
		void entry_point(/*int w, int h, const  std::vector<float>& src, std::vector<float>& dst*/) {
		int x, y, n; 
		std::byte *data = reinterpret_cast<std::byte*>(stbi_load("Imageex.png", &x, &y, &n, 0));
		std::vector  vdata = { data, data + n * x * y };
			int w = 32;
			int h = 32;
			using data_t = std::int32_t;
			std::vector<data_t> vvvV=  {
				31, 2, 4, 33, 5, 36,
				12, 26, 9, 10, 29, 25,
				13, 17, 21, 22, 20, 18,
				24, 23, 15, 16, 14, 19,
				30, 8, 28, 27, 11, 7,
				1, 35, 34, 3, 32, 6 
			};

			std::vector<data_t> vvvV_step1 = {
				31, 33, 37, 70, 75, 111,
				12, 38, 37, 47, 76, 111,
				13, 30, 51, 73, 93, 111,
				24, 47, 63, 78, 92, 111,
				39, 47,  75, 102, 113, 120,
				1, 36, 70, 73, 105, 111
			};

			std::vector<data_t> vvvV_step2_transpose = {
			31,12, 31, 24, 39, 1, 
			33,38,30,47, 8,36,
			37,37, 51,63, 75, 70,
			70, 47,73,78, 102, 73,
			75,76,93,92,113,105,
			111,111,111,120,111
			};
		//https://en.wikipedia.org/wiki/Summed-area_table#/media/File:Integral_image_application_example.svg

			std::vector<data_t> src(w * h, 1);
			std::vector<data_t> dst(w * h, 0);
			std::vector<data_t> dst_1(w * h, 0);
			std::vector<data_t> dst_2(w * h, 0);
			std::vector<data_t> dst_3(w * h, 0);
			std::vector<data_t> dst_final(w * h, 0);
			//std::iota(src.begin(), src.end(), 1);
			examples::graphs::prefixsum_alg::main_prefix_sum(w, h, src, dst);
			//examples::graphs::ASSERT_PREFIX(dst, w, h);
			examples::graphs::transposition_alg::main_tranposition(w, h, dst, dst_1, examples::graphs::transposition_alg::transposition_par_t{});
			//examples::graphs::ASSERT_TRANSPOSE(w, dst, dst_1);
			examples::graphs::prefixsum_alg::main_prefix_sum(w, h, dst_1, dst_2);
			examples::graphs::transposition_alg::main_tranposition(w, h, dst_2, dst_3, examples::graphs::transposition_alg::transposition_par_t{});
			 

			examples::main_median_filter(w, h, dst_3, dst_final, examples::median_filter_par_with_sum_area_table_t{});
			std::cout << "\n";
		//main_prefix_sum(w, h, src, dst);

	/*	transposition_alg::main_tranposition(w, h, dst, dst_1, transposition_alg::transposition_par_t{});
		ASSERT_PREFIX(dst, w, h);*/
	}
}
