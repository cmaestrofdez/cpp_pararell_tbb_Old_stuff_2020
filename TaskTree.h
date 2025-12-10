#pragma once
#include <iostream>
#include <Windows.h>
#include <assert.h>
#include <chrono>
#include < numeric >
#include < tuple >
#include "Examples.h"


#define TBB_PREVIEW_LOCAL_OBSERVER 1 
#include <tbb.h>


#define TBB_PREVIEW_FLOW_GRAPH_NODES 1
#define TBB_PREVIEW_FLOW_GRAPH_FEATURES 1


namespace tasktree::primer_intento {
	template<class T  >
	using pos_t = std::tuple<T, T>;
	using position_t = pos_t<std::int16_t>;
	using positioni16_t = pos_t<std::int16_t>;

	const static  int w = 512;
	const static  int h = 512;
	using interval2d_t = typename examples::graphs::transposition_alg::detail::interval2d< examples::nextPow2(32), examples::nextPow2(32) >;
	using split_method = examples::graphs::transposition_alg::detail::split_none; 
	using mat_ptr = typename std::shared_ptr<std::vector<float>>;
	
	void fn(int start, int size){
		int dif = size - start;
	///	std::cout << "  "<< start << " "<< size << "\n";
		if (dif <= 4) {
			
		}
		else {
			int newstart = start;
			int mid = start + dif / 2;
			int end= start + dif;
			fn(newstart, mid);
			fn(mid+1, end);
		}
	
	}
	

  
	template<typename T>
	inline 
	auto extract_windowframe (const T* table,  const positioni16_t& pinterest, const positioni16_t& windowSize, std::tuple<std::int16_t, std::int16_t, std::int16_t, std::int16_t> tablesize, const T& DefaultValue = T{1}) {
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
	struct Ctx {
		std::int16_t _width{};
		const positioni16_t& _windowSize{};
		//const std::tuple<xmin,ymin, xmax, ymax>
		const std::tuple<std::int16_t, std::int16_t, std::int16_t, std::int16_t> _tablesize{};
		Ctx() = default;
		~Ctx(){}
		Ctx(const positioni16_t& windowSize, const std::tuple<std::int16_t, std::int16_t, std::int16_t, std::int16_t> &tablesize) :_windowSize(windowSize), _tablesize{tablesize}{
			_width = std::get<2>(tablesize) - std::get<0>(tablesize);
		}
	};
	inline
	void dotask( const mat_ptr& ptr, mat_ptr& dest_ptr,  const interval2d_t& i, int w, const Ctx& ctx) {
		const auto& [startx, starty, endx, endy] = i.startend;
		float* ptable = ptr.get()->data();
		float* ptr_dst = dest_ptr.get()->data();

		for (size_t iy = starty; iy <= endy; iy++)
		{
			for (size_t ix = startx; ix <= endx; ix++)
			{
				int j = (w * iy + ix);
				if (j == 15) {
					//std::cout << "\n";
				}
				float t = extract_windowframe(ptable, { ix,iy }, ctx._windowSize, ctx._tablesize);
				//std::cout << "  " << j << " " << t << "\n";
				ptr_dst[j] = t;

			}
		}
	}

	void dowork(mat_ptr& ptr, const interval2d_t& i, int w) {
		const auto& [startx, starty, endx, endy] = i.startend;
		float * p = ptr.get()->data();
		 
		for (size_t iy = starty; iy <= endy; iy++)
		{
			for (size_t ix = startx; ix <= endx; ix++)
			{
				int j = (w * iy + ix);
			    p[w * iy + ix] += 1;
				 
			}
		}
	}
	void fn2d(const interval2d_t&i, mat_ptr&ptr , int w ) {
		
		if (!i.is_subdivisible() ) {
			const auto& [startx, starty, endx, endy] = i.startend;
			std::cout << "  " << startx << " " << starty <<" " << endx << " " << endy << "\n";
			
			dowork(ptr, i, w );
		}
		else {
			const auto& [A, B, C, D] =  i.split(split_method{});
			fn2d(A, ptr,w);
			fn2d(B, ptr, w);
			fn2d(C, ptr, w);
			fn2d(D, ptr, w);
			/*int newstart = start;
			int mid = start + dif / 2;
			int end = start + dif;
			fn(newstart, mid);
			fn(mid + 1, end);*/
		} 

	}
	void main_fn() {
		mat_ptr  ptr = std::make_shared<std::vector<float>>(std::vector<float > (64*64,0));
		//std::shared_ptr<std::vector<int>> vec = std::make_shared<std::vector<int>>(std::vector<int>{ 6, 4, 9 });
	 
		fn2d({0,0, 63, 63}, ptr, 64);
		return;
	}

	class Domain2dTask : public tbb::task {
	public:
		const interval2d_t _range;
		mat_ptr _ptr;
		mat_ptr _ptr_dst;
		const int _width;
		Ctx _ctx;
		Domain2dTask(interval2d_t range) :_range(range), _width(0), _ctx{}, _ptr_dst{ } {}
		Domain2dTask(const interval2d_t& range, mat_ptr ptr, int w, const Ctx& ctx, mat_ptr ptr_dst) :_range(range), _ptr(ptr), _width(w), _ctx{ ctx }, _ptr_dst{ptr_dst} {}
		tbb::task* execute() {
			if(!_range.is_subdivisible()){ 
				dotask(_ptr, _ptr_dst, _range, _width,_ctx);
			}
			else {
				const auto& [A, B, C, D] = _range.split(split_method{});
				Domain2dTask& taskA = *new(tbb::task::allocate_child())Domain2dTask(A,_ptr, _width, _ctx, _ptr_dst);
				Domain2dTask& taskB = *new(tbb::task::allocate_child())Domain2dTask(B , _ptr, _width, _ctx, _ptr_dst);
				Domain2dTask& taskC = *new(tbb::task::allocate_child())Domain2dTask(C, _ptr, _width, _ctx, _ptr_dst);
				Domain2dTask& taskD = *new(tbb::task::allocate_child())Domain2dTask(D, _ptr, _width, _ctx, _ptr_dst);
				tbb::task::set_ref_count(5);
				tbb::task::spawn(taskB);
				tbb::task::spawn(taskC);
				tbb::task::spawn(taskD);
				tbb::task::spawn_and_wait_for_all(taskA);
			}
			return nullptr;
		}
	};
	namespace continuation_strategy {
		class Domain2dTaskContinuationNode : public tbb::task {
		public:
			tbb::task* execute() { 
				return nullptr; 
			}
		};
		class Domain2dTaskContinuationStrategy : public tbb::task {

		public:
			const interval2d_t _range;
			mat_ptr _ptr;
			mat_ptr _ptr_dst;
			const int _width;
			Ctx _ctx;
			Domain2dTaskContinuationStrategy(interval2d_t range) :_range(range), _width(0), _ctx{}, _ptr_dst{ } {}
			Domain2dTaskContinuationStrategy(const interval2d_t& range, mat_ptr ptr, int w, const Ctx& ctx, mat_ptr ptr_dst) : _range(range), _ptr(ptr), _width(w), _ctx{ ctx }, _ptr_dst{ ptr_dst } {}
			tbb::task* execute() {
				if (!_range.is_subdivisible()) {
					dotask(_ptr, _ptr_dst, _range, _width, _ctx);
					return nullptr;
				}
				else {
					const auto& [A, B, C, D] = _range.split(split_method{});
					Domain2dTaskContinuationNode&continuationtask = *new(tbb::task::allocate_continuation())Domain2dTaskContinuationNode();
				
					Domain2dTaskContinuationStrategy& taska = *new(continuationtask.allocate_child())Domain2dTaskContinuationStrategy(A, _ptr, _width, _ctx, _ptr_dst);
					Domain2dTaskContinuationStrategy& taskb = *new(continuationtask.allocate_child())Domain2dTaskContinuationStrategy(B, _ptr, _width, _ctx, _ptr_dst);
					Domain2dTaskContinuationStrategy& taskc = *new(continuationtask.allocate_child())Domain2dTaskContinuationStrategy(C, _ptr, _width, _ctx, _ptr_dst);
					Domain2dTaskContinuationStrategy& taskd = *new(continuationtask.allocate_child())Domain2dTaskContinuationStrategy(D, _ptr, _width, _ctx, _ptr_dst);
					continuationtask.set_ref_count(4);
					//tbb::task::spawn(taska);
					tbb::task::spawn(taskb);
					tbb::task::spawn(taskc);
					tbb::task::spawn(taskd);
					return &taska;
				}
			}
		};

	}
	//https://oneapi-src.github.io/oneTBB/main/tbb_userguide/design_patterns/Local_Serializer.html
	// esto es una implementacion base de este pattern.
	// solo es para probar.
	// consiste en construir un invoke que toma workitems  creados previamente.
	// los items sera puestos en una cola de prioridad: la cola de prioridad obliga a que
	// los works items tengan un criterio para poner primero en la cola de prioridad: esto es implentado en el operador operator<();
	// esta es la razon por la que esto me interesa. puedo controlar en que lugar puedo procesar cada task en function de un 
	// criterio expresado por el operador(), por ejemplo, (no se como se haria,pero todo es pensar), puedo dar a cada work item un
	// valor que representa la carga de trabajo. se me ocurre, en funcion del area 2d que tiene el rango 2d.( priority = workitem.range.area()) un area grande iria primero
	// o tb en function del rango hacer que se intercalasen.
	// ademas otra ventaja es poder controlar el tipo de orden en el que quiero que se calculen los task. por ejemeplo cambio de priority queue a una stack  un vector o 
	// lo que sea
	// como lo hago: la primera parte del codigo esta dedicado a un simple invoquer (parecido al std . poca cosa!)
	// despues hago el work item. que es la clase base para poder crear implementaciones especiales. (esto es permitira poner alguna clase de timer en la invocacion del metodo),
	// como no tengo un puto i9 megatron super pues el vtune profiler es lo peor y no se nada de lo que pasa :  ni caches, ni localidad, ni confinamiento de tasks etc...a ciegas.
	// lo unico que puedo hacer es medir el tiempo y probar.

	namespace localserializer_pattern{
	  
		class Ctx{};
		namespace internal{

			template<typename T>
			struct is_member_ptr : public std::false_type {};
			template<typename T, typename U>
			struct is_member_ptr<T U::*> : public std::is_function<typename std::remove_cv<T>::type> {};
			template<typename T >
			constexpr bool is_member_ptr_v = is_member_ptr<T>::value;


			template<typename ...Args>
			struct extract_first_ele;


			template< typename H, typename ...Rest>
			struct extract_first_ele <extract_first_ele<H, Rest...>> {

				using head = typename  std::remove_reference<H>::type;
				using rest = extract_first_ele< Rest...>;
			};

			template< typename H, typename ...Rest>
			struct extract_first_ele < H, Rest... > {

				using head = typename  std::remove_reference<H>::type;
				using rest = extract_first_ele< Rest...>;
			};
			template< typename H >
			struct extract_first_ele <H> {
				using head = typename  std::remove_reference<H>::type;

			};


			template <class C, typename Ptr, class I, typename ...Args>
			void nostd_invk_member(Ptr C::* f, I&& inst, Args...args) {
				if constexpr (std::is_function<Ptr>::value > 0) {
					// ( (std::forward<I>(inst)).*f)( std::forward<Args>(args)...);
					if constexpr (std::is_base_of_v<  C, std::decay<I>>) {
						((std::forward<I>(inst)).*f)(std::forward<Args>(args)...);
					}
					else {
						((std::forward<I>(inst)).*f)(std::forward<Args>(args)...);
					}

					//     //    std::forward<Args>(args)...

					//         std::cout << "ptr to member "<< "\n";
				}
			}





			template <class F, typename ...Args>
			void nostd_invk(F&& f, Args&& ...args) {
				if constexpr (is_member_ptr_v<F>) {
					if constexpr (sizeof...(args) > 0) {
						nostd_invk_member(std::forward<F>(f), std::forward<Args>(args)...);
					}

					// std_invk_member( std::forward<F>(f), std::forward<Args>(args)...);
				}
				else {
				//	std::forward<F>(f)(std::forward<Args>(args)...);
				}
				//    using t =  typename is_member_ptr<F>::type;
				//     std::cout << t::value << "\n";

			}
		
		
		}
		class WorkItem {
		public:
			//worktask  _task_function;
			int _priority{-1};
			WorkItem() = default;
			WorkItem(int p) :_priority(p) {}
	 		 
			virtual ~WorkItem() {}
			WorkItem(WorkItem&&o ) :_priority(o._priority) {}

			WorkItem& operator=(WorkItem&& other) noexcept // move assignment
			{
				std::swap(_priority, other._priority);
				return *this;
			}
			bool operator<(const WorkItem&o)const{
				if (_priority < o._priority) { return true; }
				else return false;
			}
			 
			 
			virtual void  dowork(std::function<void(const interval2d_t& range)>f, const Ctx& ctx)  = 0;
		};
		class WorkItemImpl : public WorkItem{
		public:

			using WorkItem::WorkItem;
			//worktask  _task_function;
			//WorkItemImpl(int p) : WorkItem(p) {}
			WorkItemImpl() = default;
			WorkItemImpl(int p, const interval2d_t& i) : WorkItem(p) ,  _i(i) {}
			WorkItemImpl(const interval2d_t&i) :_i(i) {}
			 
			void dowork(std::function<void(const interval2d_t&range)>f, const Ctx& ctx) {
				f(_i); 
			}
			interval2d_t _i;
		private:
			
		};
		  
		template<typename F  , typename T >
		void  execute_priority_queue(F&& f, std::vector<T>&&feed) {

			tbb::concurrent_priority_queue<WorkItemImpl> pfeedqueue;
			for (size_t i = 0; i < feed.size(); i++)
			{ 
				pfeedqueue.push(std::move(feed[i]));
			}
			tbb::task_group tgroup;
			tgroup.run([&pfeedqueue, &f]() {
			
				while (!pfeedqueue.empty())
				{
					WorkItemImpl w;
					if (pfeedqueue.try_pop(w)) {
						internal::nostd_invk(&WorkItem::dowork, w, std::forward<F>(f), Ctx{});
					}

				}
			});
			tgroup.wait();
			
		} 
		template<typename F   >
		void execute(F&&f ) {
		 
			//std::vector<T> vargs = { {args...} };
			
	
			tbb::task_group tgroup;
			tbb::concurrent_priority_queue<WorkItemImpl> pfeedqueue;
			 for (size_t i = 0; i < 16; i++)
			{
				;
				pfeedqueue.push(WorkItemImpl(i ,{0,i,0,i}));
			} 

			 tgroup.run([&pfeedqueue, &f]() {
				 WorkItemImpl w;
				 while (!pfeedqueue.empty())
				 {
					 if (pfeedqueue.try_pop(w)) {
						 internal::nostd_invk(&WorkItem::dowork, w, std::forward<F>(f), Ctx{});
					 }

				 } 
			 });
			 tgroup.wait();
		}

		template<typename data_t>
		void main_localserializer_pattern(int w  , int h, const  std::vector<data_t> &table, std::vector<data_t> &dst,const primer_intento::Ctx  &ctx_filter){
			 
			 
			mat_ptr  ptr = std::make_shared<std::vector<data_t>>(table);
			mat_ptr  dest_ptr = std::make_shared<std::vector<data_t>>( dst );
			 
			std::function<void(const interval2d_t& range)> f = [&ptr,&dest_ptr, &w, &ctx_filter](interval2d_t _r) {
				//const auto& [a, b, c, d] = _r.startend;
				const auto& [startx, starty, endx, endy] = _r.startend;
				float* ptable = ptr.get()->data();
				float* ptr_dst = dest_ptr.get()->data();

				for (size_t iy = starty; iy <= endy; iy++)
				{
					for (size_t ix = startx; ix <= endx; ix++)
					{
						int j = (w * iy + ix);
					 
						/*mañana tengo que hacer esto
							mirar algun pattern mas openApi*/
						float t = extract_windowframe(ptable, { ix,iy }, ctx_filter._windowSize, ctx_filter._tablesize);
						//std::cout << "  " << j << " " << t << "\n";
						ptr_dst[j] = t;;

					}
				}
				//	tengo que terminar aqui el sume area table normal y despues tendre que hacer  
				//std::cout << "uuummmmm p " << a<< " " << b << " "<< c << " "<< d<<   "\n";
			
			};
			using type_fn =typename  std::function<void(const interval2d_t& range)>;
			std::vector<interval2d_t> nranges = examples::graphs::transposition_alg::detail::createRange2d(interval2d_t{ 0,0,w - 1,w - 1 });
			std::vector<WorkItemImpl> vv;
			for (size_t i = 0; i < nranges.size(); i++)
			{	
				vv.push_back(WorkItemImpl(i, nranges[i]));
			}
			 
			 execute_priority_queue (f ,std::move(vv));
			 std::cout << " " << "\n";
			 // WTF
			 dst = *dest_ptr.get();
			/* return  *dest_ptr.get();*/
		
		}
	}
	//template<typename T>
	class DomainTask : public tbb::task {
	public:
		
		int  *_return_v ;
		const int _size;
		const int _start;
		DomainTask(int start, int size ) :_size(size), _start{start} {}
		DomainTask(int start ,int size, int*v) :_size(size) ,_start(start){
			 _return_v =  v;
		}
		tbb::task* execute() {
			int dif = _size - _start; 
			
			if (dif <= 4) {
				//std::cout << "  " << _start << " " << _size << "\n";
				for (int i = _start; i < _start+ _size ; i++) {
					/*tengo que encontrar una subdivision y un limite de  la subdivision
						una vexz que estoy aqui hago el filter median como lo hemos hecho antes.
						puedo hacer la siibdivision como prueba fn2d*/
					_return_v[i] = i;
				}
				
				/***/
			}
			else {
				int newstart = _start;
				int mid = _start + dif / 2;
				int end = _start + dif;
				/*std::vector<T> _return_v_a;
				std::vector<T> _return_v_b;*/
				int* a_return_v = _return_v ;
				int* b_return_v = _return_v  ;
				DomainTask& a =* new(tbb::task::allocate_child())DomainTask{newstart,  mid  , &a_return_v[0]};
				DomainTask& b = *new(tbb::task::allocate_child())DomainTask{mid ,end, &b_return_v[0]};
				tbb::task::set_ref_count(3);
				tbb::task::spawn(b);
				tbb::task::spawn_and_wait_for_all(a);
				//
				 
				/*for (int i = _start; i < _size / 2 - 1; i++) {
					_return_v[i] = a_return_v[i];
				}
				for (int i = _size / 2; i < _size; i++) {
					_return_v[i] = b_return_v[i];
				}*/

				 
				int jjj = 0;

			}
			return nullptr;

		}
	};

	void main_domain2d() {
		std::vector<float>temp;
		using data_t = float;
		const int numglobalthreads = tbb::task_scheduler_init::default_num_threads();
		const int numthreads = 2;
		if (1) {

		
			std::vector<data_t> dst0(w * h);
			std::vector<data_t> dst1(w * h);
			double  sec_rer = 0;
			{

				std::vector<data_t> _table(w * h);
				std::vector<data_t> dst(w * h);
				std::iota(_table.begin(), _table.end(), 0);
				auto stdt1 = std::chrono::high_resolution_clock::now();

				examples::graphs::medianfilter:: detail::medianfilter_trueground(_table.data(), dst0.data(), { 1,1 }, { 0,w,0,h });
				auto stdt2 = std::chrono::high_resolution_clock::now();
				std::chrono::duration<double, std::milli> ms_double = stdt2 - stdt1;
				std::cout << "  miliseconds " << ms_double.count() << "\n";
				temp = dst0;
				
			}
			 
		}
		if(0){
		  
			std::vector<data_t> img_data(w * h, 0);
			std::vector<data_t> img_data_1(w * h, 1);
			std::vector<data_t> dst(w * h);
			std::vector<data_t> _table(w * h);
			std::iota(_table.begin(), _table.end(), 0);
			Ctx ctx = { {1,1},{ 0,  w  ,0, w    } };

			
			mat_ptr  ptr = std::make_shared<std::vector<float>>(_table);
			mat_ptr  dest_ptr = std::make_shared<std::vector<float>>(dst);
			tbb::task_scheduler_init init(numthreads);



			auto stdt1 = std::chrono::high_resolution_clock::now();
			tbb::task& root = *new(tbb::task::allocate_root())Domain2dTask({ 0,0, w-1 , w-1  }, ptr, w, ctx, dest_ptr);
			tbb::task::spawn_root_and_wait(root);
			auto stdt2 = std::chrono::high_resolution_clock::now();


			std::chrono::duration<double, std::milli> ms_double = stdt2 - stdt1; 
			std::cout << "  miliseconds " << ms_double.count() << "\n";
			std::vector<float >r(dest_ptr.get()->begin(), dest_ptr.get()->end());
			for (size_t i = 0; i < r.size(); i++)
			{
				 assert(temp[i] == r[i]);
			// std::cout << "  i " << i << " bruteforce  " << temp[i] << " task " << r[i] << " -> " << (temp[i] == r[i]) << "\n";
			//	 	std::cout << "  i " << i <<" " << r[i] << "\n";
			 
			}
			std::cout << " end " << "\n";
		} 
		if(0){
		
			std::vector<data_t> img_data(w * h, 0);
			std::vector<data_t> img_data_1(w * h, 1);
			std::vector<data_t> dst(w * h);
			std::vector<data_t> _table(w * h);
			std::iota(_table.begin(), _table.end(), 0);
			Ctx ctx = { {1,1},{ 0,  w  ,0, w    } };


			mat_ptr  ptr = std::make_shared<std::vector<float>>(_table);
			mat_ptr  dest_ptr = std::make_shared<std::vector<float>>(dst);
			tbb::task_scheduler_init miinit(numthreads);


			auto stdt1 = std::chrono::high_resolution_clock::now();
			tbb::task& root = *new(tbb::task::allocate_root())continuation_strategy::Domain2dTaskContinuationStrategy({ 0,0, w - 1 , w - 1 }, ptr, w, ctx, dest_ptr);
			tbb::task::spawn_root_and_wait(root);
			auto stdt2 = std::chrono::high_resolution_clock::now();


			std::chrono::duration<double, std::milli> ms_double = stdt2 - stdt1;
			std::cout << "  miliseconds " << ms_double.count() << "\n";


			std::vector<float >r(dest_ptr.get()->begin(), dest_ptr.get()->end());
			for (size_t i = 0; i < r.size(); i++)
			{
				assert(temp[i] == r[i]);
				// std::cout << "  i " << i << " bruteforce  " << temp[i] << " task " << r[i] << " -> " << (temp[i] == r[i]) << "\n";
				//	 	std::cout << "  i " << i <<" " << r[i] << "\n";

			}
			std::cout << " end " << "\n";
		}

		if (1) {
			std::vector<data_t> img_data(w * h, 0);
			std::vector<data_t> img_data_1(w * h, 1);
			std::vector<data_t> dst(w * h);
			std::vector<data_t> _table(w * h);
			std::iota(_table.begin(), _table.end(), 0);
			Ctx ctx = { {1,1},{ 0,  w  ,0, w    } };
			  localserializer_pattern::main_localserializer_pattern(w, h, _table, dst, ctx);
			for (size_t i = 0; i < dst.size(); i++)
			{
				assert(temp[i] == dst[i]);
			 

			}
		}
		
	}
	void main(){
	 
		
		
		main_domain2d();
		//main_fn();
		/* constexpr int size = 255;
		 tbb::task_scheduler_init init(4);
		int  return_v[size];
		tbb::task& root  = *new(tbb::task::allocate_root())DomainTask(0,size, return_v);
		tbb::task::spawn_root_and_wait(root);
		std::cout << " end " << "\n";*/
		 
		return;
	}
}