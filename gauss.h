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
#include <algorithm>
#include <zmmintrin.h>
 
#include <immintrin.h>
#include <chrono>
#include < numeric >
#include < tuple >
#include <filesystem>
#define TBB_PREVIEW_LOCAL_OBSERVER 1 
#include <tbb.h>



namespace gaussfilter {
	 
	
	class mistd_timer {
	private:
		std::chrono::steady_clock::time_point _starttime{};
		std::chrono::steady_clock::time_point  _endtime{  };
	public:

		mistd_timer() {}
		void start_time() {
			_starttime = std::chrono::high_resolution_clock::now();
		}
		void end_time() {
			_endtime = std::chrono::high_resolution_clock::now();
			std::chrono::duration<double, std::milli> ms_double = _endtime - _starttime;
			std::cout << "  miliseconds " << ms_double.count() << "\n";
		}


	};
	inline 
	float compute_gaussweights( int dist , float sigma = 0.5){ 
		float g = 1.0f / sqrt(2.0f * 3.14159 * sigma * sigma);
		return (g * std::expf(-(dist * dist) / (2 * sigma * sigma)));
	}
	template<typename T >
	inline
	std::tuple<int, const T&> get_normalize_coords(const std::tuple<T, T>& fpx, int w, int h, T* data) {
		const auto& [fx, fy] = fpx;
		;
		int ix = std::floorf((w ) * std::clamp(fx, 0.0f, 1.0f));
		int iy = std::floorf((h  ) * std::clamp(fy, 0.0f, 1.0f));
		if (ix < 0 || iy < 0 || ix>w - 1 || iy>h - 1) {
			return { -1 ,float{0} };
		}
		std::int32_t offset = iy * (w - 1) + ix;

		return{ offset ,data[offset]  };
	};
	template<typename T >
	inline  const T&  get_normalize_coords1(const std::tuple<T, T>& fpx, int w, int h, T* data) {
		const auto& [fx, fy] = fpx;
		 
		int ix = std::floorf((w-1)*std::clamp(fx, 0.0f, 1.0f));
		int iy = std::floorf((h-1)*std::clamp(fy, 0.0f, 1.0f));
		if (ix < 0 || iy < 0 || ix>w - 1 || iy>h - 1) {
			return   float{0}  ;
		}
		std::size_t offset = iy * (w ) + ix;

		return data[offset];
	};
	template<typename T >
	inline/* std::tuple<const T&, float, float >*/ void  get_normalize_coords2(
		const std::tuple<T, T>& normcoordsfpx, 
		int w, int h, T* data) {
		auto get_value = [data](std::tuple<int,int> px , int w, int h) {
			const auto&[ix, iy] = px;
			if (ix < 0 || iy < 0 || ix>w - 1 || iy>h - 1) {
				return   float{ 0 };
			}
			std::size_t offset = iy * (w)+ix; 
			return data[offset]; 
		};
		const auto& [fx, fy] = normcoordsfpx;
		float  fpx_x = (w - 1) * std::clamp(fx, 0.0f, 1.0f);
		float  fpx_y = (h - 1) * std::clamp(fy, 0.0f, 1.0f);
		int ipx_x = std::floorf(fpx_x);
		int ipx_y = std::floorf(fpx_y);
		const 	float dfx = fpx_x - ipx_x;
		const  float dfy = fpx_y - ipx_y;
		const std::vector<std::tuple<float, float , float >> coords = { 
			{0,0,	(1.0f - dfx) * (1.0f - dfy)},
			{1,0,			dfx  * (1.0f - dfy)},
			{0,1,    (1.f - dfx) * dfy         }, 
			{1,1,           dfx  * dfy         }  
		};
		/*empezar a repasar SIMD
		tengo que conectar esta mierda y */

		float sum = 0.f;
		float  norm = 0.f;
		for( auto &[ ix,  iy, df] : coords){
			T val = get_value({ ipx_x + ix , ipx_y + iy }, w, h);
			sum += val* df; 
			norm += val; 
		}


	};
	template<typename T>
	class biliniar_interpolation {
		
	 
	};
	template<typename T>
	class none_interpolation {};
	template<typename T>
	class median_interpolation{
	public:
		T _t00{};
		T _t01{};
		T _t10{};
		T _t11{};
		median_interpolation() = default;
		template< typename ...T>
		median_interpolation(T&& ...args) : median_interpolation{std::forward<T>(args)...} {}
		median_interpolation(const std::initializer_list<T>&list) noexcept {
			if  (list.size()==4) {
				_t00 = *list.begin();
				_t01 = *(list.begin() + 1);
				_t10 = *(list.begin() + 2);
				_t11 = *(list.begin() + 3);
			}
			
		 
		}
		median_interpolation(const T t00, const  T t01, const  T t10, const T t11)noexcept: _t00(t00), _t01(t01) , _t10(t10) , _t11(t11) {}
		T operator()(const T& normval)const {
			return(_t00 + _t01 + _t10 + _t11) / T{4.0};
		}

	};
	
	template<typename T >
	inline
		void set_normalize_coords(const std::tuple<T, T>& fpx, int w, int h, T* data, T value) {
		const auto& [fx, fy] = fpx;
		//std::cout << fx*w << " " << fy*h << "\n";
		int ix = std::floorf((w)*std::clamp(fx, 0.0f, 1.0f));
		int iy = std::floorf((h)*std::clamp(fy, 0.0f, 1.0f));
		if (ix < 0 || iy < 0 || ix>w - 1 || iy>h - 1) {
			//return { -1 ,float{0} };
		}
		std::int32_t offset = iy * (w ) + ix;
		data[offset] = value;

	};
	template<typename T >
	inline void kernel_apply(T* dst_level_ptr, int w, int h, const  T* oldsrc_prev, int oldw, int oldh, const float leveldebug = 1.0f) {



		for (int iy = 0; iy < h; iy++)
		{
			for (int ix = 0; ix < w; ix++) {

				//auto [offsethight00,d00 ] = gaussfilter::get_normalize_coords({ (ix * 2) / float(oldw), (iy * 2) / float(oldh) }, oldw, oldh, oldsrc_prev.data());
		 /**/	
				//std::cout << " px " << ix << " " << iy << " " << "\n";
					
				const float d00 = gaussfilter::get_normalize_coords1({ (ix * 2) / float(oldw), (iy * 2) / float(oldh) }, oldw, oldh, oldsrc_prev );
				// std::cout << (ix * 2) / float(oldw) << " " << (iy * 2) / float(oldw) << " " << d00 << "\n";
				 
	 const float  d01 = gaussfilter::get_normalize_coords1({ (ix * 2 + 1) / float(oldw ), (iy * 2) / float(oldh  ) }, oldw, oldh, oldsrc_prev );
	const float  d10 = gaussfilter::get_normalize_coords1({ (ix * 2) / float(oldw  ), (iy * 2 + 1) / float(oldh  ) }, oldw, oldh, oldsrc_prev );
	const float  d11 = gaussfilter::get_normalize_coords1({ (ix * 2 + 1) / float(oldw ), (iy * 2 + 1) / float(oldh  ) }, oldw, oldh, oldsrc_prev );
	gaussfilter::median_interpolation<T>interpolator{d00, d01, d10, d11};// y complicator
	//std::cout << d00 << " " << d01 << " " << d10 << " " << d11 << "->" << interpolator(0.0) << "\n";
				//gaussfilter::median_interpolation<T>interpolator{d00, d01, d10, d11};// y complicator
				gaussfilter::set_normalize_coords({ (ix) / float(w), (iy) / float(h) }, w, h, dst_level_ptr, interpolator(0.0));
				//dst_level_ptr[ix + w * iy] = 2.f; interpolator(.0f);
				int kk = 0;
			}
		}


	};
	template<typename T , typename P  , typename Fn = gaussfilter::none_interpolation<T>>
	inline void kernel_applypfor(T* dst_level_ptr, int w, int h, const  T* oldsrc_prev, int oldw, int oldh, P& p ,const  std::tuple<std::size_t , std::size_t> &gs2d,  const float leveldebug = 1.0f ,Fn fn = Fn{}) {

		const auto& [gs_x, gs_y] = gs2d;
		tbb::parallel_for(tbb::blocked_range2d<int, int>(0, w, gs_x, 0, h, gs_y), [&](const tbb::blocked_range2d<int, int>& r) {
			int ie = r.rows().end();
			int je = r.cols().end();

			for (size_t iy = r.rows().begin(); iy < ie; iy++)
			{
				for (size_t ix = r.cols().begin(); ix < je; ix++)
				{
					if constexpr( std::is_same_v<Fn, gaussfilter::none_interpolation<T>>  ){
						const float d00 = gaussfilter::get_normalize_coords1({ (ix * 2) / float(oldw), (iy * 2) / float(oldh) }, oldw, oldh, oldsrc_prev);
						gaussfilter::set_normalize_coords({ (ix) / float(w), (iy) / float(h) }, w, h, dst_level_ptr, d00);
					}
					else if constexpr(std::is_same_v<Fn, gaussfilter::median_interpolation<T>>) {
						const float d00 = gaussfilter::get_normalize_coords1({ (ix * 2) / float(oldw), (iy * 2) / float(oldh) }, oldw, oldh, oldsrc_prev);
						const float  d01 = gaussfilter::get_normalize_coords1({ (ix * 2 + 1) / float(oldw), (iy * 2) / float(oldh) }, oldw, oldh, oldsrc_prev);
						const float  d10 = gaussfilter::get_normalize_coords1({ (ix * 2) / float(oldw), (iy * 2 + 1) / float(oldh) }, oldw, oldh, oldsrc_prev);
						const float  d11 = gaussfilter::get_normalize_coords1({ (ix * 2 + 1) / float(oldw), (iy * 2 + 1) / float(oldh) }, oldw, oldh, oldsrc_prev); 
						gaussfilter::median_interpolation<T>interpolator{d00, d01, d10, d11};// y complicator
						gaussfilter::set_normalize_coords({ (ix) / float(w), (iy) / float(h) }, w, h, dst_level_ptr, interpolator(0.0));
					}
					


				}

			}
			},p);

		//for (int iy = 0; iy < h; iy++)
		//{
		//	for (int ix = 0; ix < w; ix++) {

		//		//auto [offsethight00,d00 ] = gaussfilter::get_normalize_coords({ (ix * 2) / float(oldw), (iy * 2) / float(oldh) }, oldw, oldh, oldsrc_prev.data());
		// /**/
		//		//std::cout << " px " << ix << " " << iy << " " << "\n";

		//		const float d00 = gaussfilter::get_normalize_coords1({ (ix * 2) / float(oldw), (iy * 2) / float(oldh) }, oldw, oldh, oldsrc_prev);
		//		// std::cout << (ix * 2) / float(oldw) << " " << (iy * 2) / float(oldw) << " " << d00 << "\n";

		//		const float  d01 = gaussfilter::get_normalize_coords1({ (ix * 2 + 1) / float(oldw), (iy * 2) / float(oldh) }, oldw, oldh, oldsrc_prev);
		//		const float  d10 = gaussfilter::get_normalize_coords1({ (ix * 2) / float(oldw), (iy * 2 + 1) / float(oldh) }, oldw, oldh, oldsrc_prev);
		//		const float  d11 = gaussfilter::get_normalize_coords1({ (ix * 2 + 1) / float(oldw), (iy * 2 + 1) / float(oldh) }, oldw, oldh, oldsrc_prev);
		//		gaussfilter::median_interpolation<T>interpolator{d00, d01, d10, d11};// y complicator
		//		//std::cout << d00 << " " << d01 << " " << d10 << " " << d11 << "->" << interpolator(0.0) << "\n";
		//					//gaussfilter::median_interpolation<T>interpolator{d00, d01, d10, d11};// y complicator
		//		gaussfilter::set_normalize_coords({ (ix) / float(w), (iy) / float(h) }, w, h, dst_level_ptr, interpolator(0.0));
		//		//dst_level_ptr[ix + w * iy] = 2.f; interpolator(.0f);
		//		int kk = 0;
		//	}
		//}


	};

	namespace gauss_brute {
		namespace gauss_ser {
			template<typename T, bool is_conv = std::is_convertible<float,T>::value>
			struct gaussian_filter_ser;
			template<typename T>
			struct gaussian_filter_ser<T, true> {
				//https://github.com/TheRealMJP/BakingLab/blob/6677ddbd5f90a0548e74647dd37753b2858f376d/BakingLab/PostProcessing.hlsl#L32
				void operator()(std::size_t w, std::size_t  h, const std::vector<T>& src, std::vector<T > &dst, int pxfilterwith, float sigma)const {
						auto get_val = [w, h, src ](const std::tuple<int32_t, int32_t>& px) ->std::tuple<int, const T&> {
							const auto& [ix, iy] = px;
							if (ix < 0 || iy < 0 || ix>w- 1 || iy>h- 1) {
								return { -1 ,T{0} };
							}
							std::int32_t offset = iy * w+ ix;

							return{ offset ,src[offset]  };
						};
						for (int iy = 0; iy < h; iy++){
							for (int ix	 = 0; ix< w; ix++){
						
								const auto& [offset, pxf] = get_val({ix, iy});
								T value = T{ 0 };
								float norm = 0.f;
								for (int ifx = -pxfilterwith; ifx < pxfilterwith; ifx++)
								{
									const auto& [current_offset, currentpxf] = get_val({ ix+ifx, iy });
								 
								 
									float gf  =  gaussfilter::compute_gaussweights(ifx,sigma);
									value += currentpxf *gf;
									norm += gf;
									
								}
								dst[offset] = (value / norm);
								//std::cout << "px  " <<value <<" " << (value / norm) << "\n";
							}
						}
						std::cout << "px" << "\n";
				}
				 
			};
			 
			 
		};
		namespace gauss_par {
			template<typename T>
			auto get_val(std::size_t w, std::size_t  h, const std::vector<T>& src, const std::tuple<int32_t, int32_t>& px) ->std::tuple<int, const T&> {
				const auto& [ix, iy] = px;
				if (ix < 0 || iy < 0 || ix>w - 1 || iy>h - 1) {
					return { -1 ,T{0} };
				}
				std::int32_t offset = iy * w + ix;

				return{ offset ,src[offset] };
			};
			template<typename T, bool is_conv = std::is_convertible<float, T>::value>
			struct gaussian_filter_par1d;
			template<typename T>
			struct gaussian_filter_par1d<T, true> {
				void operator()(std::size_t w, std::size_t  h, const std::vector<T>& src, std::vector<T >& dst, int pxfilterwith, float sigma, int gs){
					
					tbb::parallel_for(tbb::blocked_range<std::size_t >(0, w*h,gs), [&](tbb::blocked_range<std::size_t >& r) {

						/*std::cout << "px:start " << r.begin() <<" "<< r.end() <<" dif "<< r.end() - r.begin() << "\n";*/
						int i = r.begin();
						// 
						//// std::cout << " x :" << (i % (  w)) <<  " y: "<< (i / (w)) <<"\n";
		 
						 int ie = r.end();
						 for (size_t ix = r.begin(); ix < ie; ix++)
						 {
						//	 std::cout << " idx :" << ix <<  " x :" << (ix % (w)) << " y: " << (ix / (w)) << "\n";
							 int pix = (ix % (w));
							 int piy = (ix / (w));


							 const auto& [offset, pxf] = get_val(w,h,src,{ pix, piy });
							 T value = T{ 0 };
							 float norm = 0.f;
							 for (int ifx = -pxfilterwith; ifx < pxfilterwith; ifx++)
							 {
								 const auto& [current_offset, currentpxf] = get_val(w, h, src, { pix + ifx, piy });


								 float gf = gaussfilter::compute_gaussweights(ifx, sigma);
								 value += currentpxf * gf;
								 norm += gf;

							 }
							 dst[offset] = (value / norm);
						 }
						 //std::cout << " --" << "\n";
					});
				
				}
			};


			template<typename T, bool is_conv = std::is_convertible<float, T>::value>
			struct gaussian_filter_par2d;
			template<typename T>
			struct gaussian_filter_par2d<T, true> {
				void operator()(std::size_t w, std::size_t  h, const std::vector<T>& src, std::vector<T >& dst, int pxfilterwith, float sigma, int gs) {

					tbb::parallel_for(tbb::blocked_range2d<std::size_t, std::size_t >(0, w ,gs, 0, h, gs), [&](tbb::blocked_range2d<std::size_t >& r) {

						/*std::cout << "px:start " << r.begin() <<" "<< r.end() <<" dif "<< r.end() - r.begin() << "\n";*/
						int iy_start = r.cols().begin();
						int iy_end  =  r.cols().end();
						// 
						//// std::cout << " x :" << (i % (  w)) <<  " y: "<< (i / (w)) <<"\n";
						for (size_t iy = iy_start; iy < iy_end; iy++) {

							int ie = r.rows().end();
							for (size_t ix = r.rows().begin(); ix < ie; ix++)
							{
								//	 std::cout << " idx :" << ix <<  " x :" << (ix % (w)) << " y: " << (ix / (w)) << "\n";
								 


								const auto& [offset, pxf] = get_val(w, h, src, { ix, iy });
								T value = T{ 0 };
								float norm = 0.f;
								for (int ifx = -pxfilterwith; ifx < pxfilterwith; ifx++)
								{
									const auto& [current_offset, currentpxf] = get_val(w, h, src, { ix + ifx, iy });


									float gf = gaussfilter::compute_gaussweights(ifx, sigma);
									value += currentpxf * gf;
									norm += gf;

								}
								dst[offset] = (value / norm);
							}
						}
						
						//std::cout << " --" << "\n";
						});

				}
			};

 
		
		};//namespace
		
	}

	namespace test {

		void TEST_get__normalize_coords() {
			auto [offsetlow, __] =  gaussfilter::get_normalize_coords({ 0.5, 0.5}, 32, 32, std::vector<float>(32 * 32).data());
			std::cout << "\n";
			int j = offsetlow * 2 * 2;
			int b = 1024 / 2;
			auto [offsetlow1, d0] = gaussfilter::get_normalize_coords({ 0.5, 0.5 }, 64, 64, std::vector<float>(64*64).data());
			auto [offsetlow2,d1] = gaussfilter::get_normalize_coords({ 1.0, 1. }, 32, 32, std::vector<float>(32 * 32).data());
			
			for (int i = 0; i < 32; i++) {
				auto [offsetlow, __] = gaussfilter::get_normalize_coords({ i / 32.0f, i / 32.0f }, 32, 32, std::vector<float>(32 * 32).data());
				auto [offsetlow1, ___] = gaussfilter::get_normalize_coords({ i*2 / 64.f, i*2 / 64.0f }, 64, 64, std::vector<float>(64 * 64).data());
				auto [offsetlow2, ____] = gaussfilter::get_normalize_coords({ i * 4 / 128.f, i * 4 / 128.0f }, 128, 128, std::vector<float>(128 *128).data());
				//std::cout << offsetlow*2*2*2*2<< " "<< offsetlow2 <<  "\n";
				assert((offsetlow * 2 * 2 == offsetlow1)&&(offsetlow * 2 * 2 * 2 * 2 == offsetlow2));

			}
			//std::cout << "\n";
			//{ ix / float(w), iy / float(h) }, w, h, src_currentlevel.data()
		}
		void TEST_gaussfilter_kernel_apply() {
			int w = 4;
			int h = w ;
			std::vector<float> src(w*h,1);
			std::vector<float> dst(w * h + ((w/2 * h/2) ));
			//tengo que ampliar el numero  layers
			gaussfilter::kernel_apply(dst.data()+ w * h, w/2, h/2, src.data(), w, h, 1.0);
			//assert() debe ser 1 para todo el nivel
			std::cout;
		}
	} // ns test

	namespace pyr {
		namespace internal {
			 
			template<class In, class _Out, class Step , class Fn>
			void nostd_tranform(const  In first, const In last, _Out dest, Step step ,  Fn func) {
				for (; first != last; first+=step, dest+=step) {
					*dest = func(first);
				}

			}


			// 
	// level 0 son las dimensiones orginales. ex. 1024x1024
	// level 10 es 1x1 
	// entonces el arbol tiene 11 niveles, nlevels = 11 es decir log2(w=1024)+1; +1 es el orginal
	// para hacer esto uso computeOffset(10, 11 - 1, 1); que indicaria el ultimo nivel ed, el 10
	// retorna la posicion en NO en BYTES en el array, sino en unidades de type.
			auto computeOffset = [](int ilevel, int nlevels, std::size_t nchannels) ->std::tuple<int, int> {
				int level = 0;
				int w = 1 << nlevels;
				int currentsize = 0;
				int oldsize = 0;
				while (level <= ilevel)
				{
					currentsize = w * w * nchannels;
					if (level == ilevel) {
						//	std::cout << "level " << level << " start " << oldsize << " " << oldsize + currentsize << " " << (oldsize + currentsize) - oldsize << "\n";
						return { oldsize ,  oldsize + currentsize };
					}
					w /= 2;
					oldsize += currentsize;

					level++;


				}
				return { 0 ,  0 };
			};
			auto computeTotalSpace = [](std::size_t size, std::size_t nbytesperchannel) {
				std::size_t current = size;
				std::size_t totalsize = current * current * nbytesperchannel;
				while (current >= 1)
				{

					current /= 2;
					totalsize += current * current * nbytesperchannel;

				}
				return totalsize;
			};
			
			template<typename T>
			void save_levels(const std::filesystem::path &fd,  T * ptr,  std::size_t w = 32, std::size_t h = 32,std::size_t nchannels=1, std::tuple<std::size_t, std::size_t> level={0,1}) {
			
				auto store_lines = [](int linesize, int h, const T* datasrc, T* datadst) {
					for (size_t i = 0; i < linesize; i++)
					{
						std::memcpy(datadst, datasrc, linesize*sizeof(T));
						datasrc +=   linesize;
						datadst +=   h;
					}
				};
				auto bind_pyr= [](int w , int h,int ilevel, int  nlevelsmax ,    T* datapyr_levelsrc, T* datadst) {
					const std::size_t tilewidth = (w / nlevelsmax);
					const std::size_t tilewidthbytesize = tilewidth * sizeof(T);
					for (size_t iy = 0; iy < h; iy++)
					{
					 	std::size_t offsetdst = w * iy + (w / nlevelsmax) * ilevel;
						std::size_t offset_src = tilewidth * iy;
						T*ptrdst = datadst + offsetdst;
						const T* ptrsrc = datapyr_levelsrc + offset_src;
						std::memcpy(ptrdst, ptrsrc, tilewidthbytesize);
						//std::cout << offset << "\n";

					}
				};
				using pyr_level_t = std::vector<float>;
				auto& [levelmin, levelmax] = level; 
				const std::size_t&  nlevelsend = min(log2(w) + 1, levelmax);
				const std::size_t& nlevelsbegin = max(0, levelmin);
				const std::size_t& nlevelstorsave=nlevelsend +1-nlevelsbegin;
				 
				std::vector<pyr_level_t> vpng(nlevelstorsave, pyr_level_t(w*h*nchannels, 0));
				std::size_t sizefinal = 0;
				std::size_t cstart = 0;
				std::size_t cend= 0;
		 
				std::size_t nlevelsmax = log2(w);
				for (size_t i = nlevelsbegin; i < nlevelsend+1; i++)
				{
					std::size_t cw = 1u << (nlevelsmax - i);
					auto [start, end] = computeOffset(i, log2(w)  , nchannels);
					int wtd2 = end - start;
					int wtf =  i - nlevelsbegin;
					 
					store_lines(cw, w, ptr+start, vpng[wtf].data());
					//vpng[i]
					 
					sizefinal+= end - start;
					cstart = min(start, cstart);
					cend = max(end, cend);
					
				}
				if(0){
					int totalwidth = 8;
					int height = 4;
					int w = 4;
					int ilevel_current = 0; // va de 0 , nlevelsmax1  a totalwidth =  nlevels * wlevel;
					int nlevelsmax1 = 2;
					std::vector<std::uint8_t> dst(nlevelsmax1*w);
					bind_pyr(totalwidth, height,0, 2, nullptr, nullptr);

				}
				
				std::vector<float> vf32(nchannels * w * h * (nlevelsmax + 1));
			
				//tbb::task_group tg;
				for (size_t i = 0; i < nlevelstorsave; i++)
				{
				//	bind_pyr(w * (nlevelsmax + 1), h, i, nlevelsmax + 1, vpng[i].data(), vf32.data()); 
				}
			 
				tbb::parallel_for(tbb::blocked_range<std::size_t>(nlevelsbegin, nlevelsend + 1), [&](tbb::blocked_range<std::size_t> it) {
					std::size_t i = it.begin();
					bind_pyr(w * (nlevelsmax + 1), h, i, nlevelsmax + 1, vpng[i].data(), vf32.data());
					});
				std::vector<std::uint8_t> vu8(nchannels * w * h * (nlevelsmax + 1));
				std::transform(vf32.begin(), vf32.end(), vu8.begin(), [](const auto& d)->std::uint8_t { return d * 255.f; });
				
				
				examples::store_image_s(fd.filename().string().c_str(), w*(nlevelsmax+1), w, nchannels, {vu8.begin(), vu8.end()});
				std::cout << "\n";

			}
			
			
		}// namespace detail
		template<typename T>
		inline  std::vector<float> buildpyr(const T*datasrc, std::size_t w = 32,std::size_t h = 32, std::size_t nchannels = 1) {
			using level_t = int;
			using data_t = T;
			using dataptr_t = typename  std::shared_ptr<std::vector<T>>; 
			using tuple_t = std::tuple<int, int, level_t, dataptr_t>;
			using function_node_t = tbb::flow::function_node<tuple_t, tuple_t>;
			 
			std::size_t totalsizebytes = internal::computeTotalSpace(w, sizeof(data_t) );
			
			tbb::flow::graph g;

			int nlevels = log2(w) + 1;
			std::size_t currentsize = 0;
 
		 
			gaussfilter::mistd_timer mt;
			
			tbb::affinity_partitioner aff_par;
			tbb::auto_partitioner aut_par;

			dataptr_t  src_data = std::make_shared<std::vector<T>>(datasrc, datasrc + w * h );
			std::vector<T>  pyr_data(totalsizebytes / sizeof(T));
		 
			// kernel_apply(dst_data, 16, 16, *src_data, 32, 32);
			mt.start_time();
			std::vector<function_node_t> funs_nodes(nlevels, function_node_t(g, tbb::flow::unlimited, [&](tuple_t  i) {
				int ilevel = std::get<2>(i);

				const auto& [start, end] = internal::computeOffset(ilevel, nlevels - 1, 1);
				const auto& [starthightres, _end] = internal::computeOffset(ilevel - 1, nlevels - 1, 1);
				gaussfilter::mistd_timer mtkernel_applypfor;

				
				mtkernel_applypfor.start_time();
				gaussfilter::kernel_applypfor(
					(pyr_data.data() + start),
					std::get<0>(i), std::get<1>(i), 
					pyr_data.data() + starthightres, 
					std::get<0>(i) * 2, std::get<1>(i) * 2, 
					aut_par, { 16, 16 }, 
					ilevel + 1 ,  
					gaussfilter::median_interpolation<T>{});
				mtkernel_applypfor.end_time();
				return tuple_t{ std::get<0>(i) / 2 ,std::get<1>(i) / 2 ,std::get<2>(i) + 1,  std::get<3>(i) };
				}));


			using output_ports_type = typename tbb::flow::multifunction_node<std::tuple<int, int, level_t, dataptr_t>, std::tuple< tuple_t >>::output_ports_type;
			tbb::flow::multifunction_node<std::tuple<int, int, level_t, dataptr_t>, std::tuple<tuple_t>> m_node(g, tbb::flow::unlimited, [](const tuple_t& i_entrada, output_ports_type& outtypes) {


				std::get<0>(outtypes).try_put(tuple_t{ std::get<0>(i_entrada)   ,std::get<1>(i_entrada)  ,std::get<2>(i_entrada), std::get<3>(i_entrada) });;

				});
			tbb::flow::function_node<tuple_t, tuple_t> intermedia_func_node(g, tbb::flow::unlimited, [&](tuple_t  i) {
				int ilevel = std::get<2>(i);
				const auto& [start, end] = internal::computeOffset(ilevel, nlevels - 1, 1);

				//std::cout << "level 0 \n" << std::get<0>(i) << " " << std::get<1>(i) << " offset start, end  : " << start << " " << end << "\n";
				gaussfilter::mistd_timer mtkernel_level0;
				mtkernel_level0.start_time();
				std::copy((*src_data.get()).begin(), (*src_data.get()).end(), pyr_data.begin());
				mtkernel_level0.end_time();


				return tuple_t{ std::get<0>(i) / 2 ,std::get<1>(i) / 2 ,std::get<2>(i) + 1 , std::get<3>(i) };
				});


			tbb::flow::make_edge(tbb::flow::output_port<0>(m_node), intermedia_func_node);
			tbb::flow::make_edge(intermedia_func_node, funs_nodes[0]);
			for (size_t i = 1; i < nlevels - 1; i++)
			{ 
				tbb::flow::make_edge(funs_nodes[i - 1], funs_nodes[i]);

			} 
			m_node.try_put(tuple_t{ w,h, 0, src_data });
			g.wait_for_all();
			mt.end_time(); 
			return std::move(pyr_data);
		}
	} // namespace pyr
}
inline
void gauss_main(){
	/*tengo que hacer una version de pararell gaussfilter::kernel_apply
		hacer algo asi como  gaussfilter::kernel_apply(pararell|serrie)
	tengo que mirar a ver si el arbol me puede valer 
		pero usar pocos niveles a ver si puedo hacerlo poco y pensar como sacar los resultados! */
	gaussfilter::test::TEST_gaussfilter_kernel_apply();
	gaussfilter::test::TEST_get__normalize_coords();
	float sigma = 0.541;
	int filterradius = 3;
	if (1) {
		//tbb::flow::graph g;
		//using output_ports_type = tbb::flow::multifunction_node<int, std::tuple<  int>>::output_ports_type;
		//tbb::flow::multifunction_node<int, std::tuple<int>> m_node(g, tbb::flow::serial, [](int i, output_ports_type outtypes) {
		//	auto o = std::get<0>(outtypes);
		//	std::cout <<i<< "\n";
		//	o.try_put({ i+1 });

		//	
		//	});
		//  tbb::flow::function_node<int , int> intermedia_func_node(g, tbb::flow::serial, []( int  i){return  0 ; });
		//  tbb::flow::function_node<int, int> intermedia_func_nodeB(g, tbb::flow::serial, [](int  i) {
		//	  return  0;
		//	  });
		////tbb::flow::make_edge(tbb::flow::output_port<0>(m_node), m_node);
		//tbb::flow::make_edge(tbb::flow::output_port<0>(m_node), intermedia_func_node);
		//tbb::flow::make_edge(intermedia_func_node, intermedia_func_nodeB);
		//m_node.try_put(1);
		//g.wait_for_all();

	}

	if (1) {
	/*	tbb::flow::graph g;
		struct Output1 { int i; };
		struct Output3 { int i; };
		using mf_node_t = tbb::flow::multifunction_node<int, std::tuple< int, Output1, Output3>>;
		using output_ports_t = typename mf_node_t::output_ports_type;
		mf_node_t  mf(g, tbb::flow::unlimited, [](const  int& i, output_ports_t& output_port) {

			std::get<1>(output_port).try_put(Output1{ i });
			std::get<2>(output_port).try_put(Output3{ i });
			});
		tbb::flow::function_node<Output1, int> fun_node_A(g, tbb::flow::serial, [](Output1 o) {
			std::cout << o.i << "\n";
			return o.i;
			});
		tbb::flow::function_node<Output3, int> fun_node_B(g, tbb::flow::unlimited, [](Output3 o) {
			std::cout << o.i << "\n";
			return o.i;
			});
		tbb::flow::make_edge(tbb::flow::output_port<1>(mf), fun_node_A);
		tbb::flow::make_edge(tbb::flow::output_port<2>(mf), fun_node_B);
		mf.try_put(12);
		g.wait_for_all();*/
		 
		

	}
	if (1) {
		
		 
		const auto& [w, h, nchannels, src] = examples::load_image<float>(std::string("Image512x512_8bpp.png"));
		gaussfilter::get_normalize_coords2({ 0.10,0.20 }, 0x0f, 0x0f, src.data());
		std::vector<float> datadst = gaussfilter::pyr::buildpyr<float>(src.data(), w, h);
		gaussfilter::pyr::internal::save_levels("pyr.png", datadst.data(), w, h, 1, { 0,8 });
		std::cout << "";









		/*std::vector<float> datasrc(w*h, 1);
		; 
		gaussfilter::pyr::internal::save_levels("pyr.png", datadst.data(), w,h,1,{0,8});*/
		
		

	}
	if(0){
		
		
		const auto& [w, h, nchannels, src] = examples::load_image<float>(std::string("Image512x512_8bpp.png"));
		std::vector  fsrc(w * h * nchannels, float{ 0 });
		std::vector<float> dst(w * h * nchannels, float{ 0 });
		std::vector<float> dst_next(w * h * nchannels, float{ 0 });
		tbb::task_scheduler_init sch(12);
		gaussfilter::mistd_timer tm;
		tm.start_time();
		gaussfilter::gauss_brute::gauss_ser::gaussian_filter_ser<float>()(w, h, src, dst, filterradius, sigma);
		
		tm.end_time();

		gaussfilter::mistd_timer tm1;
		tm1.start_time();
		gaussfilter::gauss_brute::gauss_par::gaussian_filter_par1d<float>()(w, h, src, dst, filterradius, sigma, 2048);
		tm1.end_time();


		gaussfilter::mistd_timer tm2;
		tm2.start_time();
	/*	va mal por que?
			tengo que saber como se puede hacer una piramide usando graphs  con un box filter como se da a si mismo un mensaje etc repasar los nodos a ver si se me */
		gaussfilter::gauss_brute::gauss_par::gaussian_filter_par2d<float>()(w, h, src, dst, filterradius, sigma, 2048);
		tm2.end_time();

		//examples::store_image(w, h, nchannels, { dst.begin(), dst.end() });
	
	}
	if(0){

		const auto& [w, h, nchannels, src] = examples::load_image<float>(std::string("Image512x512_8bpp.png"));
		std::vector  fsrc(w * h * nchannels, float{ 0 });
		//std::transform(src.begin(), src.end(), fsrc.begin(), [](const auto& d) { return float( std::uint8_t(d) / 255.f); });
	   //auto [dst,src]=  std::tie(src, dst);
	  //std::fill(myVector.begin(), myVector.end(), 0);
	  //std::vector<float> fsrc(32 * 32 * 1, float{ 1 });
		std::vector<float> dst(w * h * nchannels, float{ 0 });
		std::vector<float> dst_next(w * h * nchannels, float{ 0 });

		gaussfilter::gauss_brute::gauss_ser::gaussian_filter_ser<float>()(w, h, src, dst, filterradius, sigma);

		examples::graphs::transposition_alg::main_tranposition(w, h, dst, dst_next, examples::graphs::transposition_alg::transposition_par_t{});
		//  
		std::swap(dst, dst_next);
		gaussfilter::gauss_brute::gauss_ser::gaussian_filter_ser<float>()(w, h, dst, dst_next, filterradius, sigma);
		std::swap(dst, dst_next);
		examples::graphs::transposition_alg::main_tranposition(w, h, dst, dst_next, examples::graphs::transposition_alg::transposition_par_t{});

		std::transform(dst_next.begin(), dst_next.end(), dst.begin(), [](const auto& d) { return d * 255.f; });


		examples::store_image(w, h, nchannels, { dst.begin(), dst.end() });
	}
	std::cout << "\n";
}