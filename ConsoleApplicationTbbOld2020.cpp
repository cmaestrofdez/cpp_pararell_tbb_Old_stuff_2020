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



// ConsoleApplicationTbbOld2020.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#include <iostream>
#include <Windows.h>
#include <assert.h>
#include <chrono>
#include < numeric >
#include < tuple >

#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif 

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"


#define TBB_PREVIEW_LOCAL_OBSERVER 1 
#include <tbb.h>


#define TBB_PREVIEW_FLOW_GRAPH_NODES 1
#define TBB_PREVIEW_FLOW_GRAPH_FEATURES 1
//C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.1\include\CL

//C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.1\lib\x64
 
 //#include <tbb/flow_graph_opencl_node.h>
#include "Examples.h"
#include "TaskTree.h"
#include "gauss.h"
#include "gauss_test.h"

 
//file:///D:/codes/code_gpu_opencl_framework_tbb_mas
long fib(long m) {
    if (m < 2) {
        return m;
    }
    else {
        return fib(m - 1) + fib(m - 2);
    }
}
class FibTask : public tbb::task {
public:
    long const _n;
     long* const _sum;
    FibTask( int n, long* sum) :_n{n}, _sum{ sum } {}
 
    tbb::task* execute() {
        if (_n < 18) {
          *_sum =  fib(_n);
        }
        else {
            long x, y;
            FibTask& left = *new(tbb::task::allocate_child())FibTask(_n-1, &x);
            FibTask& right= *new(tbb::task::allocate_child())FibTask(_n - 2, &y);
            tbb::task::set_ref_count(3);
            tbb::task::spawn(right);
            tbb::task::spawn_and_wait_for_all(left);
            *_sum = x + y;
        }
        return nullptr;
    }
};
class MyTask : public tbb::task {
public:
    tbb::task* execute()override {
        return nullptr;
    }
}; 
namespace ch11 {
    //
    void fig_11_5_pag_321() {
        // usamos conf por defecto.
        // aqui tiene que ser P=12;
        // se crea gtp con 12 threads
        // se crea un task arena implito con 12 slots. 1 para el master thread y 11 para worker threads
        const int numglobalthreads = tbb::task_scheduler_init::default_num_threads();
        // a�adimos trabajo
        tbb::parallel_for( tbb::blocked_range<std::size_t >(0,19), [](auto&a) {});
        //terminamos el trabajo
        // volvemos a a�adir trabajo. la misma configuracion de tbb. 
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 19), [](auto& a) {});
        // solo se destruiran los gtp y la task arena cuando se termonie el bloque
    }
    void fig_11_6_pag322() {
        // cambiamos el numero de threads del GTP y de la task_arena
        tbb::task_scheduler_init init(8);
        const int numglobalthreads = tbb::task_scheduler_init::default_num_threads();
        assert(numglobalthreads == 12); // CPU logical processors = 12;
        //  tendremos soft limit 8-1; edecir GTP=7 
        //  task arena implicito con 8 slots 1 para el master thread 7  para worker threads
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 19), [](auto& a) {});
        // lo mismo que antes
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 19), [](auto& a) {});
    }
    void fig_11_7_pag324() {
        //  podemos cambiar el num de threads en tiempo de ejecucion
        // creara un task arena implicito con numthreads 
        // donde 1 sera para el master thread dentro de la task arena y el resto para los slots de la task arena
        auto mi_cambio = []( int currentthreads) {
           
            
            // mandamos tasks a la al scheduler para que los meta en slots 
            tbb::parallel_for(tbb::blocked_range<std::size_t >(0, currentthreads*100), [](auto& a) {
                // slot de la task arena donde sera ejecutado;
               int slot =  tbb::this_task_arena::current_thread_index();
                // worker thread que ejecutara el codigo
               //auto tinfo = tbb::this_tbb_thread::get_id();
               // cada worker thread tiene asignado contar con el while
               tbb::tick_count t0 = tbb::tick_count::now();
               while ((tbb::tick_count::now() - t0).seconds() < 0.01);
                });
            

        };
        const int numglobalthreads = tbb::task_scheduler_init::default_num_threads();
        for (int i = 1; i < numglobalthreads; i++)
        {
            tbb::tick_count t0 = tbb::tick_count::now();
            tbb::task_scheduler_init init((int)i);
            mi_cambio(i);
            auto sec = (tbb::tick_count::now() - t0).seconds();
            std::cout << "Test using " << i << " threads took "<< sec << "seconds" << std::endl;


        }
    
    }
    auto dowork_range = [](tbb::blocked_range<std::size_t > r) { 
        tbb::tick_count t0 = tbb::tick_count::now();
        while ((tbb::tick_count::now() - t0).seconds() < 0.01);
    };
    auto dowork= []() { 
        tbb::tick_count t0 = tbb::tick_count::now();
        while ((tbb::tick_count::now() - t0).seconds() < 0.01); 
    };
    void fig_11_8_pag325() {
        
        // 1. creamos un unico GTP con 12 threads. soft_limit =11;
        // 2. creara implitamente task arena con 11 slots;
        // 3. pero creamos explitamente otra task arena . con valor por defecto de 12 threads = 1+ 11 slots para los workers
        // ejecutamos un tareas para el area explitamente construida.
        // y otros tasks para el area implicitamente construida.
        // 
        // 
        // los workers migraran a las arenas en funcion de las necesidades de trabajo de cada arena.
        tbb::task_arena arena;
        arena.execute(dowork);
        // aqui usara la arena implicita,  compartira con la explita  los workers threads del GTP
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), [](auto& a) {
            tbb::tick_count t0 = tbb::tick_count::now();
            while ((tbb::tick_count::now() - t0).seconds() < 0.01); 
            });
    }
    void fig_11_10_pag327() { 
    // schedulers y arenas son dinamicos.pueden ser construidos / destruidos explicitamente
        tbb::task_scheduler_init init(4); // construye su task arena con soft_limit=slots =3; + main thread
        tbb::task_arena customarena(3); // explicitamten creamos una task arena con 2 slots + main thread.
        std::thread t([]() { 
            //aqui hay un nuevo app thread! necesitara un scheduler + un task arena . que sera construida implicitamente .
            // la pregunta : usa la arena creada por el init? no lo dice claro en el libro.
            tbb::task_scheduler_init init(2);
            tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), dowork_range);
            });
        
        customarena.execute([=]() {
            tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), dowork_range);
            });
        // en este momento arena ya ha terminado el trabajo. desparece. los workers threads han sido tomados de GTP creados con L132 tbb::task_scheduler_init init(4); 
        // el GTP creado el L132 abastecera de workers al customarea y a la arena de init.
        // la arena de init(4) aun esta aqui.   el siguiente for usara esta arena para ejecutar los tasks
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), [](auto& a) {
            tbb::tick_count t0 = tbb::tick_count::now();
            while ((tbb::tick_count::now() - t0).seconds() < 0.01);
            });

    }
    void fig_11_12_pag329() {
        //  global control CUANTOS THREADS SON disponibles para llenar las task arenas...
        //  ed decir no cambiamos las arenas solo el GTP a difierencia de scheduler _init que cmbia el GTP y las arenas.
        // max allowed paralelismo controla en numero de worker threads en el GTP
        auto mp =  tbb::global_control::max_allowed_parallelism;
        int nt = mp * 2; // numde threads
        tbb::global_control gc(mp, nt );
        // todas las areas creadas , todas, usara el GTP que aqui se configura.
    
    }

    void fig_11_14_pag331() {
    
        int P  = tbb::task_scheduler_init::default_num_threads();
        // si p=4 entonces el GTP tendra un soflimit = 12-1; ed 12 slots en su area
        tbb::task_scheduler_init init(P * 3);
        // se usara aqui el area implicita para ejecutar las  tareas.
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), [](auto& a) {});
        {
            // aqui  cambiamos el GTP a softlimit = 8-1
            auto mp = tbb::global_control::max_allowed_parallelism;
            tbb::global_control gc(mp, 8);
            // aqui tenemos un GTP con soft limit 8-1 y un  arena "heredada" con 12-1 slots.
            tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), [](auto& a) {});

        }// aqui se destruye el scope. global control (8 ) se destruye y se crea un  tbb::task_scheduler_init por defecto, es decir si p=4 entonces el GTP.softlimit = 3 mientras que la arena tiene 12 slots!
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), [](auto& a) {});

    }
    void fig_11_15_pag332() {
        // es lo mismo que lo anterior pero si queremos que conserve el GTP cuando sea destruido en el scope tenemos que poner el tbb::global_control al principio
        int P = tbb::task_scheduler_init::default_num_threads();
        // AQUI!
        auto mp = tbb::global_control::max_allowed_parallelism;
        tbb::global_control gc(mp, P);
        // si p=4 entonces el GTP tendra un soflimit = 12-1; ed 12 slots en su area
        tbb::task_scheduler_init init(P * 3);
        // se usara aqui el area implicita para ejecutar las  tareas.
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), [](auto& a) {});
        {
            // aqui  cambiamos el GTP a softlimit = 8-1
            auto mp = tbb::global_control::max_allowed_parallelism;
            tbb::global_control gc(mp, 8);
            // aqui tenemos un GTP con soft limit 8-1 y un  arena "heredada" con 12-1 slots.
            tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), [](auto& a) {});

        }// aqui se destruye el scope. global control (8 ) se destruye y se crea un  tbb::task_scheduler_init por defecto, pero toma valores del gc del inicio de codogi  es decir si p=12 entonces el GTP.softlimit = 11 mientras que la arena tiene 12 slots!
        tbb::parallel_for(tbb::blocked_range<std::size_t >(0, 100), [](auto& a) {});

    }

}
/*
// https://stackoverflow.com/questions/12803585/example-usage-of-setprocessaffinitymask-in-c
    bool success = windows_setaffinity(3);
       std::cout << std::boolalpha << success << std::endl;
*/
inline 
bool  windows_setaffinity(int core /* set this to the core you want your process to run on */){
    HANDLE process = GetCurrentProcess();

    DWORD_PTR processAffinityMask;
    DWORD_PTR systemAffinityMask;

    if (!GetProcessAffinityMask(process, &processAffinityMask, &systemAffinityMask))
        return -1;

    //int core = 118; 
    DWORD_PTR mask = 0x1;
    for (int bit = 0, currentCore = 1; bit < 64; bit++)
    {
        if (mask & processAffinityMask)
        {
            if (currentCore != core)
            {
                processAffinityMask &= ~mask;
            }
            else
            {
                if (!(systemAffinityMask & mask))
                {
                    std::cerr << "Core " << core << " not enabled in system." << std::endl;
                }
            }
            currentCore++;
        }
        mask = mask << 1;
    }

    bool success = SetProcessAffinityMask(process, processAffinityMask & systemAffinityMask);
    return success;
 
}

namespace ch13 {
    // tbb::task_scheduler_observer permite observar cuando un thread start/end en una planificacion de task    
    // cuando un class es implentada las funciones de entrada y salida  si un master un worker threads entra o sale del
    //  the global TBB  task scheduler
    // task_arena permite un objeto de esta clase en el constructor.
    // on_scheduler_entry(bool is_worker){} nos dice que tipo de threads esta entrando / saliendo de la arena
    class pinning_observer : public tbb::task_scheduler_observer {
    public:
        pinning_observer() {
            observe(true);
        }
        ~pinning_observer() {
            observe(false);
        }
        void on_scheduler_entry(bool is_worker){
            auto number_of_slots = tbb::this_task_arena::max_concurrency();
            auto slot_number = tbb::this_task_arena::current_thread_index();
            //windows_setaffinity()
        }
        void on_scheduler_exit(){}
    };
    void  fig_13_1(){}

    void dowork_aff();

    const int numTask = 8;
    tbb::task::affinity_id a[numTask];
    class MiTask : public tbb::task{
       
        int _taskid;
    public:
        MiTask(int taskid):_taskid(taskid){}
 
        void note_affinity(tbb::task::affinity_id id)override {
            a[_taskid] = id;
        }
        tbb::task* execute()override {
            auto slot_number = tbb::this_task_arena::current_thread_index();
            tbb::task::affinity_id a_id = a[_taskid];
            if (a_id) {
                int jj = 1;
            }
            dowork_aff();
            return nullptr;
        }
    };
    void execute_task_free(bool  setaffinity) {

        tbb::task* root = new(tbb::task::allocate_root())tbb::empty_task;
        root->set_ref_count(numTask+ 1);
        for (int i = 0; i < numTask; i++) {
            // 1 creamos task que seran asignados a la arena
            tbb::task * t =  new(root->allocate_child()) MiTask(i);
            // en la primera pasada llenamos el  tbb::task::affinity_id a[numTask]; 
            // que llamara al note_affinity(), estara asignado este task al slot de la arena.
            // el metodo requiere  tbb::task::affinity_id  como no lo tenemos hacemos el truco de hacer los tasks sin cargar
            // la afinidad. pero al ser asignados a la arena se le da un  tbb::task::affinity_id es decir, se le da un slot a ese task
            // en una segunda pasada con  tbb::task::affinity_id a[] lleno hacemos lo mismo, creamos los task pero con la afinidad 
            // set_affinity(a[i]), esto nos asegura que el task{} sera asignado al slot elegido . YRECUERDA  LOS WORKER THREADS SON ASIGNADOS
            // AL slOT Y HACEN EL TRABAJO EN EL SLOT. DE MODO QUE AL ASIGNAR UN SLOT AL TASK NOS ASEGURAMOS QUE EL MISMO THREAD , ED, LA MISMO PROCESADOR EJECUTARA EL TASK!
            /*
            Affinity mailboxes:
            set_affinity solo da una pista. tbb puede ignorar set_affinity.
            Cuadno un task tiene afinidad una referencia es situada en el mailbox del thread (en el slot ) por el que tiene afinidad.
            el dispatcher solo chequea el mailbox cuando termina el trabajo de su local queueu. de modo que si el thread no chequea su mailbox rapidamente puede que otro thread robe ese task de modo que la exigencia de afinidad no se cumpla.*/
            if (a[i]&& setaffinity) {
                // 
                t->set_affinity(a[i]);
            }
          
            tbb::task::spawn(*t);
        }
        root->wait_for_all();

    }

    void dowork_aff() {

        tbb::tick_count t0 = tbb::tick_count::now();
        while ((tbb::tick_count::now() - t0).seconds() < 0.01);

    }
    void fig_13_3() {
        execute_task_free(false);
        execute_task_free(true);
    }
}
namespace ch14 { //prioridades
    /*
    hay tres prioridades : nomral, low, hight
    se usa task.enqueu() para darle la prioridad
    pero hay que tener cuidado. un task con baja prioridad puede tener un lock sobre un shared recurso y bloquearlo durante mucho tiempo por que no puede hacer otra cosa
    */


    class Spinner : public tbb::task {
    public:
        int id;
        char* str;
        int len;
        tbb::task* execute()override {
            ch13::dowork_aff();
            return nullptr;
        }
    };
    void enqueu_task(tbb::priority_t priority) {
        // error C4996: 'tbb::task::enqueue': was declared deprecated
        //tbb::task::enqueue(*new(tbb::task::allocate_root()) Spinner(),priority);
    }
    void fig_14_2() {
        
    }




    void fig_14_03() {
        tbb::task_group tg;
        
        //en ambos casos se ha declarado deprecated tcg.set_priority(tbb::priority_high); tbb::task::enqueue
        //https://github.com/oneapi-src/oneTBB/issues/243 esta deprecated. no tocar el bajo nivel
        /*std::thread t0([]() {
            tbb::task_group_context tcg;
            tcg.set_priority(tbb::priority_high);
            tbb::parallel_for(0, 15,  [&](auto& a) {
                ch13::dowork_aff();
                });
            
            });
        std::thread t1([]() {
            tbb::task_group_context tcg;
            tcg.set_priority(tbb::priority_normal);
            tbb::parallel_for(0, 15, [&](auto& a) {
                ch13::dowork_aff();
                });

            });
        t1.join();
        t0.join();*/


    }
    // usamos task group y una priprity queue concurrente pag 383
    /*podemos hacer un priorities task a mano. usando una data struct como una queue de prioridades para ello,
usamos una queue concurrente y para cada task hacemos que el work item haga el trabajo o no,
prioriy queue obliga al Work item a tener un operador de comparacion para ordenar la queue . a mayor prioridad
estara mas cerca de la head que es de donde saca el qorka ejeecutar.*/
    class WorkItem {
    public:
        int _priority;
        WorkItem() = default;
        WorkItem(int priority):_priority(priority){}
        
        bool operator<(const WorkItem& o)const {
            if (_priority < o._priority) {
                return true;
            }
            else {
                return false;
            }
        }
        void dowork_item( ) {
            ch11::dowork();
        }

    };
  
    void fig_14_04() {
        tbb::concurrent_priority_queue<WorkItem> PQUEUE;
        tbb::task_group tg;
        for (int i = 0; i < 10; i++)
        {
            PQUEUE.push({ i });
            tg.run([&PQUEUE]() {
                WorkItem w;
                if (PQUEUE.try_pop(w)) {
                    w.dowork_item();

                }

                });
            tg.wait();
        }
        
    }
   

        
}//namespace ch14 {

// file:///D:/emule/Intel%20Threading%20Building%20Blocks.pdf
/* tasks */

namespace threadbuildingblocksbook {
    static const int cutoff = 10;
    namespace ch9taskscheduler {
        namespace fig10__serial {
            long fib_serial(long n) {
                long x, y;
                if (n < 2) {
                    return n;
                }
                else {
                    x = fib_serial(n - 2);
                    y = fib_serial(n - 1);
                    return x + y;
                }
            
            }
        }
        namespace fig10_6_taskgroup{
            long pararell_with_taskgroup(long n){
                if (n < cutoff) {
                   return  fib(n);
                }
                else {
                    long x, y;
                    /*long x, y;
                    tbb::parallel_invoke(
                        [&]() {x = pararell_with_taskgroup(n - 1);}, 
                        [&]() {y = pararell_with_taskgroup(n - 2); });
                    return x + y;*/
                    tbb::task_group tg;
                    tg.run([&]() {x = pararell_with_taskgroup(n - 1); });
                    tg.run([&]() {y = pararell_with_taskgroup(n - 2); });
                    tg.wait();
                    return x + y;
                }
            }

        }
        
        namespace fig10_8 {
           
            class FibTask : public tbb::task {
            public:
                long *const _sum;
                int const  _n;
                FibTask(int n, long* sum) :_n{ n }, _sum{ sum } {}
                tbb::task* execute() {
                    if (_n < cutoff) {
                      *_sum =fib(_n);
                    }
                    else {
                        long x, y;
                        // usamos allocate_child . a�adira a cada nodo su padre
                        // Como funciona el task scheduling: el sch evalua un task graph. el graph dirigido. los nodos son tasks. 
                        //cada task  apunta a un padre. 
                        //si no tiene padre apunta a null. 
                        // podemos consultar cual es su padre a traves de task::parent() readonly.
                        // cada task tiene un ref_count : cuenta el numero de tasks que tiene como padre.
                        // cada task tiene una profundidad : normalmente es mayor que la de su padre.ejemplo fig 9 - 2
                        //  usando blocking style es decir , este caso :
                        //            A.se crea el  task A.
                        //            B este crea dos tasks hijos.
                        //            C los  hijos son ejecutatos.y se comunican con el padre a traves de la  ptr task::parent()
                        //             .D : los hijos son destruidos.
                        // se construye el grafo.
                        // todos los nodos tienen una depth 
                        
                       // A pesar de que breadth first usa mucha memoria es mejor para mantener los procesadores ocuapados.EL SCHE IMPLEMENTA BREADTH FIRST.
                       //    la politica del sche para ello que se sigue :
                       //      1.cada thread tiene su ready pool(especificamente cada slot en la task arena tiene una deque que es a una lista enlazada).
                       //      2.un task va a una de estas queue  (se usa un spawn())cuando esta preparado para run
                       //      3.cada worker threads de la task arena roba si el master thread lo decide, task de la local deque de otro slot(del tail de la dequeu)

                        // la queue es un arrray de listas.las listas estan ordenadas por task depth.y las listas son tratadas como stacks.
                        // task son pushed en el left side y son sacadas del left side.


                       // las reglas para tomar taks de la lista : cuando un w thread participa en task graph evaluation y un work thread necesita un nuevo task para ejecutarse extrae de la lista usando las siguientes reglas :
                       //     1.usa el task retornado por el exceute method por el previus task(cuando hacemos la allocation de los task podemos usar allocate_root, allocate_child etc).la regla no se aplica cuando retorna a null
                       //     2.toma el task del frente de la lista de mayor profundidad el su propia dequeu.en el digujo task E
                       //     3.roba de otra dequeu : toma la menos profunda de las listas de otra dequeu en otro slot.el task G

                       // un task es metido en la dequeu(creo yo que esto es llamado ready pool)
                       //     conforme a tres criterios :
                       //          1.cuando un task es spwaned.
                       //          2.cuando un task se ha marcado para la reejecuion recyle_to_reexecute
                       //          3.cuando la ref_count del task llega a ser 0, es decir, cuando sus hijos han dedrementado el ref_count hasta 0, o sea, cuando los hijos han  terminado su trabajoel padre es spawn


                       //en suma el schedu :
                       // roba usando breathfirst y manda a trabajar depth first.



                        FibTask& a = *new(tbb::task::allocate_child())FibTask(_n - 1, &x);
                        FibTask& b = *new(tbb::task::allocate_child())FibTask(_n - 2, &y);
                        // ponemos la referencia  de 3 elementos.
                        // el nodo padre que en espera hasta que a y b hayan sido ejecutados.(retornen el metodo con null);
                        // el padre sabra que toca ser ejecuado cuando su reference count sea 0
                        tbb::task::set_ref_count(3);
                        tbb::task::spawn(b);
                        // y esperamos hasta que se completen ambos nodos.
                        // depues calculamos  la suma.
                        tbb::task::spawn_and_wait_for_all(a);
                        *_sum = x + y;


                    }
                    return nullptr;
                }

            };
            long pararell_fib(long n){
                long sum;
                tbb::task& root = *new(tbb::task::allocate_root())FibTask(n, &sum);
                tbb::task::spawn_root_and_wait(root);
                return sum;
            }
            
        }

        namespace fig10_10_Continuacion_pag174_tbbbook {
            // pag 174 de thread building blocks
           //  spawn_and_wait_for_all() espera a que todos los child tasks esten completos.
           //  pero esto puede ser ineficiente, el scheduler intentara mantener los workers trabajando por eso robara task de otros threads(slots).
           //  el scheduler limita sus posibles elecciones de tasks a los   mas tasks mas profundos de las queues.
           //  esto limita la politica de tomar los task menos profundos .(el breath first creo.roba en breath first)

           //     una manera  de  evitar esta condicion es hacer que el padre no espere.sino simplemente swpan los hijos y retorne.los hijos no son allocated como hijos del padre sino como
           //     HIJOS DEL CONTINUATION TASK DEL PADRE.por eso hay que hacer FibContinuation
            // el padre al retornar su metodo  es destruido inmediatamente
            /*
                este es el nodo continuation. es un task
                como nodo que es tendra una ref_count con el numero de hijos , estos seran
                ejecutados . cuando son ejecutados decrementan el ref_count del nodo continuation.
                Cuando llega a 0 el task continuation  es spawn() planificado para su ejecucion
            */
            class FibContinuation : public tbb::task {
            public:
                long* const _sum;
                long _x, _y;
                FibContinuation(long* sum) :_sum(sum) {}
                // este metodo se ejecuta siempre despues de haber calculado x, y
                tbb::task* execute() {
                    *_sum = _x + _y;
                    return nullptr;
                }

            };
            struct  FibTask : public tbb::task {
                long* const _sum;
                const long _n;
                FibTask(long n, long* sum) : _n(n), _sum(sum) {}
                tbb::task* execute() {
                    if (_n < cutoff) {
                        *_sum = fib(_n);
                        return nullptr;
                    }
                    else {
                        FibContinuation& c = *new(tbb::task::allocate_continuation())FibContinuation(_sum);
                        //el padre aqui no tiene set_ref_count() de modo que cuando retorna se considera
                        //ejecutado.ES EL CONTINUATION task el que es dependiente de que sus dos hijos se terminen.
                        //con esto logramos que la estructura del grafo no se bloquee esperando hijos.
                        //si el arbol tiene muchos niveles todos los niveles superiores deben esperar que otros niveles mas profundos sea ejecutados
                        FibTask& a = *new(c.allocate_child())FibTask{ _n - 2,&c._x };
                        FibTask& b = *new(c.allocate_child())FibTask{ _n - 1,&c._y };
                        c.set_ref_count(2);
                        tbb::task::spawn(b);
                        tbb::task::spawn(a);
                        // cuando esta this termina la ejecuacion se le preguntara por si es el padre de algun nodo.
                        // no lo es. se lo hemos dado a FibCOntinuation.
                        // no es padre. y  tiene ref_count = 0. entonces se destruye.
                        // FibCOntinuation es ahora el task que espera a que termine  sus childs para sea asignado a un worker thread (spawn).
                        //RESULTADO: el arbol no esta bloquedo 
                        return nullptr;
                    }
                }
            };
            long pararell_fib(long n) {
                long sum;
                tbb::task& root = *new(tbb::task::allocate_root())FibTask(n, &sum);
                tbb::task::spawn_root_and_wait(root);
                return sum;
            }

        }
        using Continuation = fig10_10_Continuacion_pag174_tbbbook::FibContinuation;
        namespace fig10_11_fig10_15_scheduler_by_pass_pag149_tbbbook {
            class FibTask : public tbb::task {
            public:
                long* _sum;
                long _n;
                FibTask(long n, long* sum): _sum(sum), _n(n){}
                tbb::task* execute() {
                    if (_n < cutoff) {
                        *_sum = fib(_n);
                        return nullptr;
                    }
                    else {
                        // tbb::task::allocate_continuation()  produce el nodo continuacion que tiene profundida
                        // igual a "this" de modo que ira  a la local queue del slot del task arena en la parte baja.
                        // los w-threads que pillen trabajo tomaran este task primero.(depth-first)
                        // los w-threads que roben trabajo lo haran al final(breadsth-first)
                        // la cosa  es que Continuation task y sus hijos no dependen de la realizacion del graph para ser calculados.

                        Continuation& c = *new(tbb::task::allocate_continuation())Continuation{_sum};
                        FibTask &a = *new(c.allocate_child())FibTask{ _n - 2, &c._x };
                        FibTask &b = *new(c.allocate_child())FibTask{ _n - 1, &c._y };
                        // le demos a c, la continuation, el numero de children que se requiere para que el task c sea
                        // spawn a un slot del task_arena.
                        c.set_ref_count(2);

                        
                      
                  
                        //return nullptr;  NO scheduler by pass. es decir, no hay overhead para la planificacion en el scheduler.
                        // va directamente a una local queue del task arena, sin hacer que el master-thread tenga que planificarlo,
                        // ahorrando un trabajo que seria innecesario
                        tbb::task::spawn(b);
                        return &a;

                    }
                    
                }
            };
            long pararell_fib(long n) {
                long sum;
                tbb::task& root = *new(tbb::task::allocate_root())FibTask(n, &sum);
                tbb::task::spawn_root_and_wait(root);
                return sum;
            }
        }
        inline void main_(){
        
        
        
            int n = 45;
            {
                tbb::tick_count t0 = tbb::tick_count::now();
                int r = threadbuildingblocksbook::ch9taskscheduler::fig10__serial::fib_serial(n);
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using SERIAL                      " << sec << " seconds" << std::endl;
            }
            {
                tbb::tick_count t0 = tbb::tick_count::now();
                int r = threadbuildingblocksbook::ch9taskscheduler::fig10_6_taskgroup::pararell_with_taskgroup(n);
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using TASK_GROUP                  " << sec << " seconds" << std::endl;
            }
            {
                tbb::tick_count t0 = tbb::tick_count::now();
                int r = threadbuildingblocksbook::ch9taskscheduler::fig10_8::pararell_fib(n);

                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using  WITH GRAPH std             " << sec << " seconds" << std::endl;
            }

            {
                tbb::tick_count t0 = tbb::tick_count::now();
                int r = threadbuildingblocksbook::ch9taskscheduler::fig10_10_Continuacion_pag174_tbbbook::pararell_fib(n);
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using Continuation without bypass " << sec << " seconds" << std::endl;
            }
            {
                tbb::tick_count t0 = tbb::tick_count::now();
                int r = threadbuildingblocksbook::ch9taskscheduler::fig10_11_fig10_15_scheduler_by_pass_pag149_tbbbook::pararell_fib(n);
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using Continuation with bypass    " << sec << " seconds" << std::endl;
            }
        
        
        
        
        }
    }
}
namespace Ch16_Tuning_TBB_Algorithms_Granularity_Locality_Parallelism_Determinism {
    //algunas cosas:
    // dos props que tenemos que tener en cuenta:
    // 1.granularida: cantidad de trabajo que hace un task.
    // 2.data localidad de dos tipos:
    //      2.1 en mem
    //      2.2 en el cache: hay que reducir los load/stores a mem . 
    // el obj de la granularidad consiste en hacer que el task tenga suficiente trabajo de modo que si tenenmos
    // que subdividir un rango el rango sea lo suficientemente grande como para generar un task que no necesite
    // estar constantemente planificandose en el scheduler
    // la medida estandar es un limite por debajo :  un task que tarde menos de 1 ms(10000cyclos) es un task demasido
    // peque�o
    // tbb para for,reduce, deterministic_reduce, usa distintos mecanismos automaticos: los particioners / ranges.
    // particionerson algoritmos que permiten dividir el rango de trabajo en funcion de las necesidades(de los escenarios)
    // la idea base puede ser escrita asi:
    /*          tbb::blocked_range<std::size_t > r(0, 100);
                while (r.is_divisible())
                {
                    
                    r = tbb::blocked_range<std::size_t >(r, tbb::split());
                    r.begin(), r.end() / 2;

                }*/

    // el metodo is_divisible() es el que decide el tama�o del rango , edecir, el trabajo que un w-thread realizara con ese task
    // hay tres tipos basicos:
    // simple_articioner : divide el rango hasta que los subbloques tengan el grainsize indicado .
    // auto_articioner : es el particioner por defecto para for,reduce,scan. tiene grain size = 1
    //                   divide el rango hasta que los subbloques tengan el grainsize indicado . pero la divisi�n no es
    //                   homogenea, sino que depende  de un "algoritmo".. creo que tiene en cuenta afinidad thread-procesador
    // static_particioner :  dado los w-threads divide el  rango entre ellos y los mapea directamente.
    //                      no hay posibilidad de load balancing(planificacion).
    //                      sirve para NUMA sobre todo(creo)
    //afinity_partcioner : es STATIC + AUTO . es decir, busca que el trabajo de los threads esten por igual repartidos , y cada
    //                    bloque de trabajo es asignado a un procesador + cache(jerarqu�a)
    //.
    // el GRAIN_SIZE 
    // el �nico particioner en el que el grain size realmente es importante es el simple particioner.
    // cuando es usado el algoritmo subdivide el rango total  hasta is_divible()retorne false
    static inline void spinWaitForAtLeast(double sec = 0.0) {
        if (sec == 0.0) return;
        tbb::tick_count t0 = tbb::tick_count::now();
        while ((tbb::tick_count::now() - t0).seconds() < sec);
    }
    
    template<typename P>
    inline static double fig16_4_executePfor(const P &p,int N , int  num_trials,  int GRAIN_SIZE , double tpi){
 
        auto stdt1 = std::chrono::high_resolution_clock::now();
        //tbb::tick_count t0;
        for (int t = -1; t < num_trials; ++t) {
            //if (!t) t0 = tbb::tick_count::now();
            tbb::parallel_for(
                tbb::blocked_range<int>{(int)0, N,std::size_t(GRAIN_SIZE)},
                [&](const tbb::blocked_range<int>& r) {

                    int e = r.end();
                    for (int i = r.begin(); i < e; i++)
                    {
                        spinWaitForAtLeast(tpi);
                    }
                }
            );
        } 
        //tbb::tick_count t1 = tbb::tick_count::now();
        auto stdt2 = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> ms_double = stdt2 - stdt1;
        
        return ms_double.count() / num_trials;

    }
    void BECHMARK_fig16_4(){
        const int trails = 20;
        const int N =  262144;
        const double tpi = 0.00002;
      
        for (int gs = 1, i = 0; gs <= N; gs *= 2, ++i) {
                
               long secondsmeid =  fig16_4_executePfor(tbb::simple_partitioner(), N, trails, gs, tpi);
               std::cout << "tbb::simple_partitioner()  i " << i << " GRAIN_SIZE " << gs << " seconds "<< secondsmeid <<" ms " << "\n";
        }

        for (int gs = 1, i = 0; gs <= N; gs *= 2, ++i) {

            long secondsmeid = fig16_4_executePfor(tbb::auto_partitioner(), N, trails, gs, tpi);
            std::cout << "tbb::auto_partitioner()  i " << i << " GRAIN_SIZE " << gs << " seconds " << secondsmeid << " ms " << "\n";
        }
        for (int gs = 1, i = 0; gs <= N; gs *= 2, ++i) {

            long secondsmeid = fig16_4_executePfor(tbb::affinity_partitioner(), N, trails, gs, tpi);
            std::cout << "tbb::affinity_partitioner()  i " << i << " GRAIN_SIZE " << gs << " seconds " << secondsmeid << " ms " << "\n";
        }

        for (int gs = 1, i = 0; gs <= N; gs *= 2, ++i) {

            long secondsmeid = fig16_4_executePfor(tbb::static_partitioner(), N, trails, gs, tpi);
            std::cout << "tbb::static_partitioner()  i " << i << " GRAIN_SIZE " << gs << " seconds " << secondsmeid << " ms " << "\n";
        }
       
        int jjj = 2;
    
    }
    void fig16_6_transposition_serial(int N, double * A, double *B){
        for (size_t iy = 0; iy < N; iy++)
        {
            for (size_t ix = 0; ix < N; ix++)
            {
                B[ix * N + iy] = A[iy * N + ix];
            }

        }
    }
    //usa un procedimiento recursivo dos fases. la primera fase es la recursiva:
    // divide 
    void fig16_6_transposition_cache_friendly_recursive(int N, int ib, int ie,int jb,int je ,double* A, double* B, int gs) {
        int ilen = ie - ib;
        int jlen = je - jb;
        if (ilen > gs || jlen > gs) {
            if(ilen>jlen){
                int imid = (ib + ie) / 2;
                fig16_6_transposition_cache_friendly_recursive(N, ib, imid, jb, je, A, B, gs);
                fig16_6_transposition_cache_friendly_recursive(N, imid, ie, jb, je, A, B, gs);
            }
            else {
                int imid = (jb + je) / 2;
                fig16_6_transposition_cache_friendly_recursive(N, ib, ie, jb, imid, A, B, gs);
                fig16_6_transposition_cache_friendly_recursive(N, ib, ie, imid, je, A, B, gs);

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
    template<typename P>
    void fig16_6_par(int N,   double* A, double* B, int GRAIN_SIZE,const P&p){
        tbb::parallel_for(
            tbb::blocked_range2d<int, int>{(int)0, N, std::size_t(GRAIN_SIZE),(int)0, N, std::size_t(GRAIN_SIZE)},
            [&](const tbb::blocked_range2d<int, int>& r) {

                int ie= r.rows().end();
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
    
    template<typename P>
    void fig16_14par_particioner(double v, double* A, int  N, int GRAIN_SIZE, P& p) {
        // si usamos affinity particioner llamamos varias veces este metodo.
        // el affinity recopilara la informacion sobre la carga de trabajo de cada intervalo.
        // en el siguinte iteracion asignara a division del rango distinta, al mismo tiempo que usara
        // affinidad para asociar cada rango recalculado al mismo cache(procesador)
 
       tbb::parallel_for(tbb::blocked_range<int>(0, N,GRAIN_SIZE),[A, v](const tbb::blocked_range<int>& r){
           
           int e = r.end();
           for (int i = r.begin(); i < e; i++)
           {
               A[i] += v;
           }
           
           }, p);
        
    }
    void BECHMARK_fig16_9_CacheOblivious() {
        // la forma en que hacemos que estos problemas sean cache frienly es reducir los problemas a mas
        // peque�os problemas hasta el punto en que el subproblema sea adecuado enacaje adecuadamente el el 
        // cache. No la linea de cache, si no el subbloque fit bien dentro del cache. Fig 16-7 
        //la observacion clave es que el cache puede tener 4 elementos en la linea de cache.la clave aqui es que sea lo suficientemente grande como para  meter todos las lineas de b.si no lo es, digamos que tiene solo 8 lineas necesitara evic las lineas  ya cargadas y reload las siguientes
        //sin embargo si dividimos el problema en subbloques, es decir, en submatrices cada vez que metemos datos en el ca
        //che estos seran reutilizados
        //escribimos el serial code
        
        {
            std::vector<double> A(100, 0);
            std::iota(A.begin(), A.end(), 0);
            std::vector<double> B(100);
            fig16_6_transposition_serial(10, A.data(), B.data());
            int jjj = 10;
        }
        {
            std::vector<double> A(100, 0);
            std::iota(A.begin(), A.end(), 0);
            std::vector<double> B(100);
            fig16_6_transposition_cache_friendly_recursive(10,0, 10, 0, 10, A.data(), B.data(), 2);
            int jjj = 10;
        }
        {
            std::size_t size = 1024*1024;
            std::size_t N = std::sqrt(size);
            for (int gs =1 ; gs < (1<<8) ; gs <<= 1) {
                std::vector<double> A(size, 0);
                std::iota(A.begin(), A.end(), 0);
                std::vector<double> B(size);
                tbb::tick_count t0 = tbb::tick_count::now();
                fig16_6_par(N, A.data(), B.data(), gs, tbb::simple_partitioner());
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using   tbb::simple_partitioner()      " <<" GRAIN_SIZE " << gs <<" TIME: " << sec << " seconds" << std::endl;
               
            }
           
        }
        {
            std::size_t size = 1024 * 1024;
            std::size_t N = std::sqrt(size);
            for (int gs = 1; gs < (1 << 8); gs <<= 1) {
                std::vector<double> A(size, 0);
                std::iota(A.begin(), A.end(), 0);
                std::vector<double> B(size);
                tbb::tick_count t0 = tbb::tick_count::now();
                    tbb::auto_partitioner ato_par;
                fig16_6_par(N, A.data(), B.data(), gs, ato_par);
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using   tbb::auto_paricioner()" << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;

            }

        }
        {
            std::size_t size = 1024 * 1024;
            std::size_t N = std::sqrt(size);
            for (int gs = 1; gs < (1 << 8); gs <<= 1) {
                std::vector<double> A(size, 0);
                std::iota(A.begin(), A.end(), 0);
                std::vector<double> B(size);
                tbb::tick_count t0 = tbb::tick_count::now();
                // asigna igual trabajo a los w-threads. para depues usar los subrangos y asignarlos a un procesador(y sus caches)
                // pero esto significa que tiene que crear un historial y por esto tiene ser una instancia separada.
                // esto no es el metodo
                //pero cuidado:  tbb::affinity_partitioner debe ser una referencia no puede ser constante. 
              /*  tbb::affinity_partitioner affi_p;
                fig16_6_par(N, A.data(), B.data(), gs,  affi_p);*/
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using   tbb::auto_paricioner()" << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;

            }

            

        }
        {
            std::size_t size = 1024 * 1024 *4;
             
            for (int gs = 1; gs < (1 << 8); gs <<= 1) {
                std::vector<double> B(size);
                std::cout << "\n\n";
                int M = 10;
                tbb::affinity_partitioner affi_p;
                for (int iter = 0; iter < M; iter++) {
                    tbb::tick_count t0 = tbb::tick_count::now();

                  fig16_14par_particioner(1.0, B.data(), B.size(), gs, affi_p);
                    auto sec = (tbb::tick_count::now() - t0).seconds();
                    std::cout << "Test using   tbb::affinity_paricioner() " << " iteration " << iter << " GRAIN_SIZE " << gs << " TIME: " << sec << " seconds" << std::endl;
                }


            }
        }
        int jjj = 10;
    
    }
                           


}
//
//Functional Nodes
//
//Functional nodes do computations in response to input messages(if any), and send the result or a signal to their successors.
//
//    continue_node
//    function_node
//    input_node
//    multifunction_node
//    async_node

//
//Buffering Nodes
//Buffering nodes are designed to accumulate input messages and pass them to successors in a predefined order, depending on the node type.
//    overwrite_node
//    write_once_node
//    buffer_node
//    queue_node
//    priority_queue_node
//    sequencer_node


//
//Service  
//These nodes are designed for advanced control of the message flow, such as combining messages from different paths in a graph or limiting the number of simultaneously processed messages, as well as for creating reusable custom nodes.
//    limiter_node
//    broadcast_node
//    join_node
//    join_node Policies
//    split_node
//    indexer_node
//    composite_node




namespace Ch3_Ch17_Flow_Graphs_Beyond_the_Basics {
    namespace f3_10 {
        // https://github.com/wjakob/tbb/blob/master/src/test/test_composite_node.cpp

        void main_start_f3_10(){
            std::vector<std::vector<float>> streamvectorschleft({{1,1,1,1}});
            std::vector<std::vector<float>> streamvectorschright({ {2,2,2,2} });
            using vector_t = std::vector<float>;
            tbb::flow::graph g;
            int cnt = 0;
            // tbb::flow::source_node en function del valor retornado, ,active() sera como un loop
            tbb::flow::source_node<int> initial_node(g, [streamvectorschleft, &cnt](const int i)->bool {
                if (cnt >= 2) {
                    return false;
               }
                cnt++;  
                return  streamvectorschleft.size()>i;
                 
                }, false);
            tbb::flow::function_node<int, vector_t > left_node(g, tbb::flow::serial, [streamvectorschleft](int i)->vector_t {
                return streamvectorschleft[i]; 
                } );
            tbb::flow::function_node<int, vector_t > right_node(g, tbb::flow::serial, [streamvectorschright](int i)->vector_t 
                {return streamvectorschright[i]; 
                });
            tbb::flow::function_node<vector_t ,  vector_t > add_left_node(g, tbb::flow::unlimited, [](vector_t imgleftchannel)->vector_t {
                
                return imgleftchannel; 
                });
            tbb::flow::function_node<vector_t ,  vector_t > add_right_node(g, tbb::flow::unlimited, [](vector_t imgrightchannel)->vector_t {
                std::transform(imgrightchannel.begin(), imgrightchannel.end(), imgrightchannel.begin(), [](auto&f) {return 12.f; });
                 return imgrightchannel; 
               
                });
            tbb::flow::join_node<std::tuple< vector_t, vector_t >, tbb::flow::queueing> join_mergeimges_node(g );
            
             tbb::flow::function_node<std::tuple< vector_t, vector_t > , vector_t> merge_node(g, tbb::flow::unlimited, [](std::tuple< vector_t, vector_t > chs)->vector_t {
                 return std::get<0>(chs); 
                 });

            tbb::flow::function_node< vector_t , vector_t> write_node(g, tbb::flow::unlimited, [](vector_t  chs)->vector_t {
                std::cout << "write_node" << "\n";
                return  chs ; 
            });

            tbb::flow::make_edge(initial_node, left_node);
            tbb::flow::make_edge(initial_node, right_node);
            tbb::flow::make_edge(left_node, add_left_node);
            tbb::flow::make_edge(right_node, add_right_node);
             tbb::flow::make_edge(add_left_node, tbb::flow::input_port<0>(join_mergeimges_node));
            tbb::flow::make_edge(add_right_node, tbb::flow::input_port<1>(join_mergeimges_node));
            tbb::flow::make_edge(join_mergeimges_node, merge_node);
             tbb::flow::make_edge(merge_node, write_node);
             initial_node.activate();
            g.wait_for_all(); 
            int iii = 1;
        }


        void main_start_f3_10_continue_node() {
            using vector_t = std::vector<float>;
         
            // continue node es dificil porque es facil. 
            // es una especie de join node. pero no pasa shared memory. solo pasa mensajes. cuando un continue_nodo tiene tantos 
            // predecesores creara un contador con ese numero. cuendo recibe de sus predecesores mensajes 
            // contara las veces que son recibidos. cuando el numero de recepciones es igual al numero de  predecesores
            // entonces el nodo comienza su ejecucion.
            // es una especie de fence en el que se para la ejecucion del grafo hasta que no se den las condiciones.
            // esto puede ser utilizado para hacer foward sustitucion: un nodo calcula la  el bloque (0,0).
            // cuando lo ha calculado  puede calcular el (1,0) . manda un mensaje vacio.
            // depues (1, 0) cuando ha sido calculado manda msns a (2,0)(1,1).
            // etc. mira en PRO TBB PAG 101 
            //
            {
                tbb::flow::graph g;
                tbb::flow::broadcast_node< tbb::flow::continue_msg > initial_node(g);


                tbb::flow::continue_node<  tbb::flow::continue_msg> A(g, [](tbb::flow::continue_msg) {
                    //return   tbb::flow::continue_msg{};
                    });
                tbb::flow::continue_node<  tbb::flow::continue_msg> B(g, [](tbb::flow::continue_msg) {
                    //return   tbb::flow::continue_msg{};
                    });
                tbb::flow::continue_node<  tbb::flow::continue_msg> C(g, [](tbb::flow::continue_msg) {
                    //return   tbb::flow::continue_msg{};
                    });
                tbb::flow::make_edge(initial_node, A);
                tbb::flow::make_edge(initial_node, B);
                tbb::flow::make_edge(A, C);
                tbb::flow::make_edge(B, C);
                //tbb::flow::make_edge(function_node0, continuation_node);
                //tbb::flow::make_edge(function_node0, write_node);
                initial_node.try_put(tbb::flow::continue_msg{});
                g.wait_for_all();
                int iii = 1;
            }
            {
                // otro ejemplo de tbb::flow::continue_node. medianamente funcional
                // esta basado en backforward matrix soluction tbb pro  pag 101.pdf
                // solo hacemos la matrix cell struct (un lambda ).
                // en el operator hacemos el trabajo. aqui debe incluir un task anidado, por ejemplo un reduce.
                //  el subblocke de matrix es asignado en el constructor de la struct. 
                // el start del grafo es iniciado por      node00.try_put(tbb::flow::continue_msg{}); 
                // usa lso datos como shared memory, por ese hay que tener cuidado con el orden de ejecuacion, y esa es la 
                // razon de continue_node mantener un orden de ejecucion sin tener que sincronizar los task anidados
                // https://spec.oneapi.io/versions/latest/elements/oneTBB/source/flow_graph/dependency_flow_graph_example.html

                using vector_t = std::vector<double>;
                std::size_t N = 32;
                std::size_t size = N * N;
                vector_t A(size);
                vector_t X(N);
                vector_t b(N);
                std::iota(A.begin(), A.end(), 10);
                std::iota(X.begin(), X.end(),10);
                tbb::flow::graph g;
                using node_t = tbb::flow::continue_node<  tbb::flow::continue_msg>;

                struct MatrixCell {
                    std::shared_ptr<const double*> Aptr;
                    std::shared_ptr<double*> bptr;
                    std::shared_ptr<double*> xptr;
                     
                    std::size_t _i{};
                    std::size_t _j{};
                    std::tuple<std::size_t, std::size_t> _blocksize{};
                    struct TodoOneThing{};
                    struct TodoAnotherThing {};
                    MatrixCell() = default;
                    explicit MatrixCell(std::size_t i, std::size_t j, std::size_t blocksize,const double*A , double *X, double* B  ) 
                        :_i(i),
                        _j(j), 
                        Aptr(std::make_shared<const double*>(A)),
                        bptr(std::make_shared< double*>(X)),
                        xptr(std::make_shared< double*>(B)),


                        _blocksize({ blocksize, blocksize })
          
                    {};
                    MatrixCell(TodoOneThing) {}
                    MatrixCell(TodoAnotherThing) {}
                    void operator()(tbb::flow::continue_msg){
                        const double** a = Aptr.get();
                         double** bb = bptr.get();
                        const double n = *a[0];
                         double bn = *bb[0];
                         bn = 3.1415;
                        std::cout << "(" << _i << "" << _j <<")\n";
                    }

                };
               
                MatrixCell{ MatrixCell::TodoAnotherThing{} };
                node_t node00(g, MatrixCell{0,0, N ,A.data(), X.data() , b.data()});
                node_t node10(g, MatrixCell{1, 0, N  ,A.data(), X.data() , b.data() });
                node_t node11(g, MatrixCell{1, 1, N  ,A.data(), X.data() , b.data() });
                node_t node20(g, MatrixCell{2, 0, N  ,A.data(), X.data() , b.data() });
                tbb::flow::make_edge(node00, node10);
                tbb::flow::make_edge(node10, node11);
                tbb::flow::make_edge(node10, node20);
                //// usamos este try put para descandenar el trabajo.
                node00.try_put(tbb::flow::continue_msg{});
                g.wait_for_all();
                int iii = 1;
            }
        }

        //BROADCAST NODE. TOMA UNA ENTRADA dada por el user por try_put(Ctr) y la emite a tantos nodos
        // como esten declarados en make_edge. el broadcast no altera lo que se le manda en la entrada. 
        // solo lo hace pasar
        void main_start_f3_10_broadcast_node() {
            using vector_t = std::vector<float>;
            tbb::flow::graph g;
            tbb::flow::broadcast_node<uint64_t> init_broadcast(g);
            tbb::flow::function_node<uint64_t, vector_t> A_function_node0(g, tbb::flow::serial, [](uint64_t i)->vector_t {
                
                return vector_t{float(i)};
                
                });
            tbb::flow::function_node<uint64_t, vector_t> B_function_node0(g, tbb::flow::serial, [](uint64_t i)->vector_t {
                
                return vector_t{ float(i) };
                
                });
            tbb::flow::join_node<std::tuple<vector_t, vector_t>, tbb::flow::queueing> C_join_node(g);
            tbb::flow::function_node <std::tuple<vector_t, vector_t>, vector_t>D(g, tbb::flow::unlimited, [](std::tuple<vector_t, vector_t> o) {
                return vector_t{std::get<0>(o)[0], std::get<0>(o)[0] };
                });
            tbb::flow::make_edge(init_broadcast, A_function_node0);
            tbb::flow::make_edge(init_broadcast, B_function_node0);
            tbb::flow::make_edge(A_function_node0, tbb::flow::input_port<0>(C_join_node));
            tbb::flow::make_edge(B_function_node0, tbb::flow::input_port<1>(C_join_node));
            tbb::flow::make_edge(C_join_node, D);
            init_broadcast.try_put(10);
            vector_t oout(2, 0);
            
            g.wait_for_all();
            D.try_get(oout);
            int iii = 1;

        }
        void main_start_f3_10_multifunction_node() {
            {
                tbb::flow::graph g;
                // WARNING!CUIDADO!ACHTUNG!!!
                //           1. TIENE QUE IR CON UNA REF!!! oputput_ports_t & output_ports!
                //           2. std::get<0>(outtypes).try_put({ i_entrada / 2, i_entrada / 2 });; si lo haces de otro modo no funciona
                // multifunction node : recibe msns desde un puerto de entrada y puede generar uno o mas mensajes que pueden
                //ser emitidos a sus sucesores.
                // la salida este nodo esta empaquetada en una tupla pejemplo  std::tuple< int, Output1>;
                // cuando pondemos  std::get<1>(output_ports).try_put(Output1{}); usamos el output 1 al siguiente node. convenientemente tenemos que se�alarlo en el make_node
                struct Output1 {};
                using mf_node_t = tbb::flow::multifunction_node<int, std::tuple< int, Output1>>;
                using oputput_ports_t = typename mf_node_t::output_ports_type;

                //using ouput_post1_type = 

                mf_node_t  mf(g, tbb::flow::unlimited, [](int i, oputput_ports_t & output_ports) {
                    std::get<0>(output_ports).try_put(0);
                    std::get<1>(output_ports).try_put(Output1{});
                    //std::get<1>(output_ports).try_put(std::make_tuple(1, 1));
                    });

                tbb::flow::make_edge(tbb::flow::output_port<0>(mf), mf);
                mf.try_put(12);
                g.wait_for_all();
            }
            {
                tbb::flow::graph g;
                struct Output1 { int i; };
                struct Output3 { int i; };
                using mf_node_t = tbb::flow::multifunction_node<int, std::tuple< int, Output1, Output3>>;
                using output_ports_t = typename mf_node_t::output_ports_type;
             mf_node_t  mf(g, tbb::flow::unlimited, [](int i, output_ports_t output_port) {
                 std::get<1>(output_port).try_put(Output1{i});
                 std::get<2>(output_port).try_put(Output3{i});
                 });
             tbb::flow::function_node<Output1, int> fun_node_A(g, tbb::flow::unlimited, [](Output1 o) {return o.i; });
             tbb::flow::function_node<Output3, int> fun_node_B(g, tbb::flow::unlimited, [](Output3 o) {return o.i; });
             tbb::flow::make_edge(tbb::flow::output_port<1>(mf), fun_node_A);
             tbb::flow::make_edge(tbb::flow::output_port<2>(mf), fun_node_B);
             mf.try_put(12);
             g.wait_for_all();

            }
        //https://spec.oneapi.io/versions/latest/elements/oneTBB/source/flow_graph/input_node_cls.html
        }

        //
        //Buffering Nodes
        //Buffering nodes are designed to accumulate input messages and pass them to successors in a predefined order, depending on the node type.
        //    overwrite_node
        //    write_once_node
        //    buffer_node
        //    queue_node
        //    priority_queue_node
        //    sequencer_node
        // BUFFER NODE recibe mensajes y los almacena . los mesnajes seran enviados en un orden arbitrario.
        void main_start_f3_10_buffer_node() {
            {
                //hay tres modos de manejar consumo de recursos en un grafo
                //(1) use a limiter_node, 
                //(2) use concurrency limits, and /or 
                //(3) use a tokenpassing pattern aka buffer_node
                // DEF: un buffer_node recibe mensajes ilimitadamente y los almacena.
                //      estos msns son enviados en un orden arbitrario.
                tbb::flow::graph g;
                using token_t = int;
                // toma un int de entrada: esto es lo que mandaremos por el grafo al buffer
                // el primiero sera igual a 0 retornada true. el graph se ejecuta.
                // el resto nada
                int cnt = 0;
                tbb::flow::source_node<token_t> src_node(g, [&cnt]( int& i) {
                    i = 100;
                    cnt++;
                    return cnt==0;
                    });
                // token es lo que acumula y envia
                tbb::flow::buffer_node<token_t> buf_node(g);
                tbb::flow::function_node<token_t, float> fun_node(g, tbb::flow::unlimited, [](const token_t t) {
                    return float(t);
                    });
                tbb::flow::make_edge(src_node, buf_node);
                tbb::flow::make_edge(buf_node, fun_node );
                // aqui viene una cosa IMPORATANTE: llenamos el token buffer con los tokens que queremos emitiir
                for (size_t i = 0; i < 3; i++)
                {
                    buf_node.try_put(i);
                }
                src_node.activate();
                g.wait_for_all();


               
            }
        }
        // sequencer_node es una buffer que recibe mensajes almacenandolos. y los emite 
        // en un orden . el orden viene dado por el body que hay que al squencer_node .
        // 
        void main_start_f3_10_sequencer_node() {
            // un sequencer node es un buffer que saca mensajes en orden de llegada  tbbpro 481.pdf
            struct Message {
                std::size_t id;
                std::string msn;
                Message(std::size_t i):id(i), msn(std::string{std::to_string(i)}) {}
            };
            using MessagePtr = std::shared_ptr<Message>;
            tbb::flow::graph g;
            tbb::flow::function_node<MessagePtr, MessagePtr> fn_node(g, tbb::flow::unlimited, [](MessagePtr msnptr) {
                msnptr->msn += std::string("");
                return msnptr;
                });
            // obligara a que los mensajes sean mandados al siguiente node en orden numerico
            tbb::flow::sequencer_node<MessagePtr> ordering_seq_node(g, [](MessagePtr msn) {
               return msn->id;
                });

          
            tbb::flow::function_node<MessagePtr, int, tbb::flow::rejecting> fun_last_node(g, tbb::flow::serial, [](MessagePtr ptr) {
                std::cout << ptr->msn << "\n";
                return 0; });
            tbb::flow::make_edge(fn_node, ordering_seq_node);
            tbb::flow::make_edge(ordering_seq_node, fun_last_node);
 
            for (size_t i = 0; i < 11; i++)
            {
                fn_node.try_put(std::make_shared<Message>(i));
            }
           
            g.wait_for_all();
            int jj = 0;
        
        }
        // es un buffer que almacena  mensajes.
        // emite los mensajes como una cola de prioridad.
        // hay que sobre escribir el operator de menor para que pueda ordenar el buffer donde guarda los mensajes que ha recibido
        void main_start_f3_10_prioriyqueue_node() {
            // un sequencer node es un buffer que saca mensajes en orden de llegada  tbbpro 481.pdf
            struct Message {
                using MessagePtr = std::shared_ptr<Message>;
                std::size_t id;
                std::string msn;
                Message(std::size_t i) :id(i), msn(std::string{std::to_string(i)}) {}
                bool operator<(const MessagePtr& ptr) {
                    if (id < ptr->id) {
                        return true;
                    }
                    else {
                        return false;
                    }
                }
            };
            using MessagePtr = Message::MessagePtr;
            tbb::flow::graph g;
            tbb::flow::function_node<MessagePtr, MessagePtr> fn_node(g, tbb::flow::unlimited, [](MessagePtr msnptr) {
                msnptr->msn += std::string("");
                return msnptr;
                });
            // obligara a que los mensajes sean mandados al siguiente node en orden priority queue
            tbb::flow::priority_queue_node<MessagePtr> priority_node(g);


            tbb::flow::function_node<MessagePtr, int, tbb::flow::rejecting> fun_last_node(g, tbb::flow::serial, [](MessagePtr ptr) {
                std::cout << ptr->msn << "\n";
                return 0; });
            tbb::flow::make_edge(fn_node, priority_node);
            tbb::flow::make_edge(priority_node, fun_last_node);

            for (size_t i = 0; i < 11; i++)
            {
                fn_node.try_put(std::make_shared<Message>(i));
            }

            g.wait_for_all();
            int jj = 0;

        }
        static inline void spinWaitForAtLeast(double sec = 0.0) {
            if (sec == 0.0) return;
            tbb::tick_count t0 = tbb::tick_count::now();
            while ((tbb::tick_count::now() - t0).seconds() < sec);
        }
         
        //limiter node emite cada mesn entrante , no lo cambia,   a sus suecsores.
         //el node cuenta los msns recibidos . cuando alcanza un limite deja de emitir
         // el nodo tiene un segundo input que es usado para decrementar la cuenta de mensajes,
        // cuando el  limiter ha enviado el ultimo mensaje debe comenzar otra vez a almacenar los nuevos entrantes.
        // para eso usa  tbb::flow::make_edge(fn_node, limit_node.decrement); de lo contrario que se pierden?
        void main_start_f3_10_limiter_node() {
         
            class BigObject {
            public:
                int id;
              
                BigObject() = default;
                BigObject(int i):id(i) {};
                BigObject(const BigObject& tpcpy) : id(tpcpy.id)
                {
                    spinWaitForAtLeast(0.001);
                    std::cout << "cpy ctor" << "\n";
                }
                ~BigObject() {
                    std::cout << "dctr para " << id << "\n";
                }
            };
            if(0){
                // el limiter_node PERMITE Y LIMITA ALCANZAR SOLO 3 OBJTETOS BigObjectPtr AL MISMO TIEMPO
                // si hay 10 objetos solo 3 son procesados!
                using BigObjectPtr = std::shared_ptr<BigObject>;
                tbb::flow::graph g;
                int cnt = 0;
                
                tbb::flow::source_node<BigObjectPtr> source_n(g, [&cnt](BigObjectPtr& boout) {
                    if (cnt < 10) {
                        boout = std::make_shared<BigObject>(cnt);
                        std::cout << "obj creado el obejcto" << cnt << "\n";
                        cnt++;
                        return true;
                    }
                    else {
                        return false;
                    }
                    });
                tbb::flow::limiter_node<BigObjectPtr> limit_node(g, 6);
                tbb::flow::function_node<BigObjectPtr, tbb::flow::continue_msg> fn_node(g, tbb::flow::unlimited, [](BigObjectPtr c) {
                    std::cout << "obj ha alcanzado fn_node " << c->id << "\n";
                    spinWaitForAtLeast(0.0001);
                   
                    return tbb::flow::continue_msg{};
                    });
                tbb::flow::make_edge(source_n, limit_node);
                tbb::flow::make_edge(limit_node, fn_node);
                // IMPORTANTE:limit_node.decrement  SI NO PODENEMOS ESTO ESL LIMITER SOLO DEJARA PASAR N LIMITE 
                // ES decir, este enlace permite informar al limit_node que deje pasar al fn_node un nuevo elemento
                tbb::flow::make_edge(fn_node, limit_node.decrement);
                source_n.activate();
                g.wait_for_all();
            }
            {
                // hay otro modo de hacer de limitar la concurrencia en un function node: usar tbb::flow::rejecting policy.
                // es lo mismo que antes pero solo indicando al function node que permita planificar  solo  3 tasks al tiempo .
                // en el codigo: lanzamos 10 msn de incicio que produciran BigObjectPtr. se enviaran a function_node.
                // este tiene limitado la concurrencia con 3 elementos al tiempo. spinWaitForAtLeast(0.0001); simula el trabajo en este nodo
                using BigObjectPtr = std::shared_ptr<BigObject>;
                tbb::flow::graph g;
                int cnt = 0;

                tbb::flow::source_node<BigObjectPtr> source_n(g, [&cnt](BigObjectPtr& boout) {
                    if (cnt < 10) {
                        boout = std::make_shared<BigObject>(cnt);
                        std::cout << "obj creado el obejcto" << cnt << "\n";
                        cnt++;
                        return true;
                    }
                    else {
                        return false;
                    }
                    });
                tbb::flow::function_node<BigObjectPtr, tbb::flow::continue_msg, tbb::flow::rejecting> fn_limit_node(g, 3 , [](BigObjectPtr c) {
                    std::cout << "obj ha alcanzado fn_node " << c->id << "\n";
                    spinWaitForAtLeast(0.0001);

                    return tbb::flow::continue_msg{};
                    });
                tbb::flow::make_edge(source_n, fn_limit_node);
                source_n.activate();
                g.wait_for_all();
            }
        }




        // SPLIT NODE recibe una tupla del nodo anterior. y emite por su output port los 
        // los elementos de la tupla. Ejemplo :  tbb::flow::split_node<std::tuple<BigObjectPtr, BigObjectPtr>> 
        // recibira tuplas como  std::tuple<BigObjectPtr, BigObjectPtr>  . las "almacena" y las envia 
        // por orden de la tupla  por sus puertos de salida.
        // usamos  tbb::flow::make_edge(std::get<0>(splitnode.output_ports()), A_fn_rcvfromsplit_fn_node);
                // tbb::flow::make_edge(std::get<1>(splitnode.output_ports()), B_fn_rcvfromsplit_fn_node);
        // para que cada elemento BigObjectPtr de std::tuple<BigObjectPtr, BigObjectPtr>    vaya a una fn_rcvfromsplit
        
        void main_start_f3_10_split_node() {
            class BigObject {
            public:
                int id;

                BigObject() = default;
                BigObject(int i) :id(i) {};
                BigObject(const BigObject& tpcpy) : id(tpcpy.id)
                {
                    spinWaitForAtLeast(0.001);
                    std::cout << "cpy ctor" << "\n";
                }
                ~BigObject() {
                    std::cout << "dctr para " << id << "\n";
                }
            };


            using BigObjectPtr = std::shared_ptr<BigObject>;
            tbb::flow::graph g;
            int cnt = 0;
            //CUIDADO con la referencia "&" ! std::tuple<BigObjectPtr, BigObjectPtr>& t;
            tbb::flow::source_node<std::tuple<BigObjectPtr, BigObjectPtr>> source_n(g, [&cnt](std::tuple<BigObjectPtr, BigObjectPtr>& t) {
                if (cnt < 1) {
                    cnt++;
                    t = std::make_tuple<BigObjectPtr, BigObjectPtr>(std::make_shared<BigObject>(1), std::make_shared<BigObject>(2));
                    return true;
                }
                else {
                    return false;
                }
             
                
                });
            tbb::flow::split_node<std::tuple<BigObjectPtr, BigObjectPtr>> splitnode(g);
            tbb::flow::function_node < BigObjectPtr, tbb::flow::continue_msg> A_fn_rcvfromsplit_fn_node(g, tbb::flow::unlimited, [](BigObjectPtr o) {
                std::cout << " A_fn_rcvfromsplit_fn_node : " << o->id << "\n";
                return tbb::flow::continue_msg{};
                });
            tbb::flow::function_node < BigObjectPtr, tbb::flow::continue_msg> B_fn_rcvfromsplit_fn_node(g, tbb::flow::unlimited, [](BigObjectPtr o) {
                std::cout << " B_fn_rcvfromsplit_fn_node : " << o->id << "\n";
                return tbb::flow::continue_msg{};
                });
            
            tbb::flow::make_edge(source_n, splitnode);
            tbb::flow::make_edge(std::get<0>(splitnode.output_ports()), A_fn_rcvfromsplit_fn_node);
            tbb::flow::make_edge(std::get<1>(splitnode.output_ports()), B_fn_rcvfromsplit_fn_node);
            source_n.activate();
        
            g.wait_for_all();

            static_assert(std::is_same<tbb::flow::split_node<std::tuple<BigObjectPtr, BigObjectPtr>>::input_type, std::tuple<BigObjectPtr, BigObjectPtr>>::value); 
            tbb::flow::split_node<std::tuple<BigObjectPtr, BigObjectPtr>>::output_ports_type;
            tbb::flow::split_node<std::tuple<BigObjectPtr, BigObjectPtr>>::input_type;
            int iii = 0;
        }


        // INPUT NODE es un node que emite msns. EL user invocara estos mensajes a discrecion proveyendo al input node
        // de una funcion  que lanzara susu reultados al grafo.
        // solo hay un problema: esta version de tbb no permite input_node. estpoy e la version tbb 2020 update 4.
        // mas info https://oneapi-src.github.io/oneTBB/main/tbb_userguide/use_input_node.html
        void main_start_f3_10_input_node() {
            tbb::flow::graph g;
            int cnt = 0;
            //tbb::flow::input_port

           /* 
            tbb::flow::make_edge(input_n, fn_limit_node);
            source_n.activate();*/
            g.wait_for_all();
        }


        // MULTIFUNCTION_NODE : rcv mensajes  en una entrada. y genera usando un body msns a
        // nodos sucesores

        void main_start_f3_10_multifunction_node_2() {
            class BigObject {
            public:
                int id;

                BigObject() = default;
                BigObject(int i) :id(i) {};
                BigObject(const BigObject& tpcpy) : id(tpcpy.id)
                {
                    spinWaitForAtLeast(0.001);
                    std::cout << "cpy ctor" << "\n";
                }
                ~BigObject() {
                    std::cout << "dctr para " << id << "\n";
                }
            };

            {

                using BigObjectPtr = std::shared_ptr<BigObject>;
                tbb::flow::graph g;
                int cnt = 0;
                //CUIDADO con la referencia "&" ! std::tuple<BigObjectPtr, BigObjectPtr>& t;
                tbb::flow::source_node<BigObjectPtr> source_n(g, [&cnt](BigObjectPtr & t) {
                    if (cnt < 1) {
                        cnt++;
                        t = std::make_shared<BigObject>(0);
                        return true;
                    }
                    else {
                        return false;
                    }
                });
                using output_ports = tbb::flow::multifunction_node<BigObjectPtr, std::tuple<BigObjectPtr, BigObjectPtr> >::output_ports_type;
                tbb::flow::multifunction_node<BigObjectPtr, std::tuple<BigObjectPtr, BigObjectPtr> > multi_node(g, tbb::flow::unlimited, []( BigObjectPtr ptr, output_ports outport  ) {
                    // el node recibe BigObjectPtr, y retorna  std::tuple<BigObjectPtr, BigObjectPtr> . pero hay que especificar los output channels en cada elemento de la tupla
                    auto& port0 = std::get<0>(outport);
                    port0.try_put(std::make_shared<BigObject>(1));
                    auto& port1 = std::get<1>(outport);
                    port1.try_put(std::make_shared<BigObject>(2));
                    });


                tbb::flow::function_node < BigObjectPtr, tbb::flow::continue_msg> A_fn_rcvfromsplit_fn_node(g, tbb::flow::unlimited, [](BigObjectPtr o) {
                    std::cout << " A_fn_rcvfromsplit_fn_node : " << o->id << "\n";
                    return tbb::flow::continue_msg{};
                    });
                tbb::flow::function_node < BigObjectPtr, tbb::flow::continue_msg> B_fn_rcvfromsplit_fn_node(g, tbb::flow::unlimited, [](BigObjectPtr o) {
                    std::cout << " B_fn_rcvfromsplit_fn_node : " << o->id << "\n";
                    return tbb::flow::continue_msg{};
                    });
                tbb::flow::make_edge(source_n, multi_node);

                tbb::flow::make_edge(tbb::flow::output_port<0>(multi_node), A_fn_rcvfromsplit_fn_node);
                tbb::flow::make_edge(tbb::flow::output_port<1>(multi_node), B_fn_rcvfromsplit_fn_node);
                source_n.activate();
                g.wait_for_all();

                int iii = 0;
            }
        }
        
    }
    namespace TUTOS {
        
        namespace granularidad {
            static inline void spinWaitForAtLeast(double sec = 0.0) {
                if (sec == 0.0) return;
                tbb::tick_count t0 = tbb::tick_count::now();
                while ((tbb::tick_count::now() - t0).seconds() < sec);
            }
            void tutos_17_1_serial_form453pdf(int num_trails, int num_w){
                 
                 
                tbb::tick_count t0 = tbb::tick_count::now();
                for (size_t i = 0; i < num_trails; i++)
                {
                    for (size_t i = 0; i < num_w; i++)
                    {
                        spinWaitForAtLeast(0.0001);
                    }

                }
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test tutos_17_1_serial_form453pdf() using "  << sec << "seconds" << std::endl;
            }

            //El multifunction_node esun nodo que hace las veces de un for.el nodo  ejecuta el task y envia el mensaje y espera a su entrada.
            // el msn es enviado antes de que el body task returns : en este gap de tiempo otro thread puede robar el task que el try_put genera

            void tutos_17_2_loop(int num_trails, int num_w) {
                tbb::tick_count t0 = tbb::tick_count::now();
                tbb::flow::graph g;
                using node_t = tbb::flow::multifunction_node<int, std::tuple<int>>;
                node_t n(g, tbb::flow::unlimited, [num_w](int i, node_t::output_ports_type &outport) {
                    spinWaitForAtLeast(0.0001);
                    //eso try_put INMEDIATAMENTE crea un nuevo task.
                    // esto hace que el msn sea enviado antes de que el body retorne de modo
                    // que otro  thread puede robar ese task . problem creo que tiene que planificar y eso produce
                    // overhead !
                    if (i + 1 < num_w) {
                        std::get<0>(outport).try_put(i + 1);
                    }
                 
                    });
                tbb::flow::make_edge(tbb::flow::output_port<0>(n), n);
                for (size_t i = 0; i < num_trails; i++)
                {
                    n.try_put(0);
                    g.wait_for_all();
                }
               
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test tutos_17_2_loop() using " << sec << "seconds" << std::endl;
                
            }

            //estamos en el caso f17-3 en el que se requiere mucho work stealing: ahora no creamos un ciclo. 
            // solo ejecuamos el nodo. el master ejecuta un serial loop. 
            // habra un monton de task creados.
            // dado que el unico que hace try_put es el master thread todos los task seran creados y metidos en la local queue del master thread.
            // lo que significa que todos los worker threads que participan en la ejecucion
            // (en la arena) deberan robar de la local dequeu de l master thread. 
            void tutos_17_3_master_thread(int num_trails, int num_w) {
                tbb::tick_count t0 = tbb::tick_count::now();
                tbb::flow::graph g;
                using node_t = tbb::flow::multifunction_node<int, std::tuple<int>>;
                node_t n(g, tbb::flow::unlimited, [num_w](int i, node_t::output_ports_type& outport) {
                    spinWaitForAtLeast(0.0001);

                    //if (i + 1 < num_w) {
                    // /*   std::get<0>(outport).try_put(i + 1);*/
                    //}
                    });
                tbb::flow::make_edge(tbb::flow::output_port<0>(n), n);
                //  
                for (size_t i = 0; i < num_trails; i++)
                {
                    // aqui comiena un master thread
                    // este try put pone num_w * num_w task en la local queue 
                    // del master thread i. esto significa que el planificador
                    // tiene que estar constantemente robando los siguientes tasks
                    // generados. lo que siginifica que hay una alta cantidad de  overhead debido
                    // a la planificacion
                    for (size_t i = 0; i < num_w; i++)
                    {
                        n.try_put(0);
                    }
                    //
                    g.wait_for_all();
                }
               
                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "tutos_17_3_master_thread  using " << sec << "seconds" << std::endl;

            }


            void tutos_17_3_fg_per_worker(int num_trails, int num_w) {
                tbb::tick_count t0 = tbb::tick_count::now();
                tbb::flow::graph g;
                using node_t = tbb::flow::multifunction_node<int, std::tuple<int>>;
                node_t n(g, tbb::flow::unlimited, [num_w](int i, node_t::output_ports_type& outport) {
                    spinWaitForAtLeast(0.0001);

                    //if (i + 1 < num_w) {
                    // /*   std::get<0>(outport).try_put(i + 1);*/
                    //}
                    });
                tbb::flow::make_edge(tbb::flow::output_port<0>(n), n);
                //  
                for (size_t i = 0; i < num_trails; i++)
                {
                    // aqui comiena un master thread
                    // este try put pone num_w * num_w task en la local queue 
                    // del master thread i. esto significa que el planificador
                    // tiene que estar constantemente robando los siguientes tasks
                    // generados. lo que siginifica que hay una alta cantidad de  overhead debido
                    // a la planificacion
                    for (size_t i = 0; i < num_w; i++)
                    {
                        n.try_put(0);
                    }
                    //
                    g.wait_for_all();
                }

                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "tutos_17_3_master_thread  using " << sec << "seconds" << std::endl;

            }
            void tutos_17_serial_fg_master_fg_perworker() {

                // el objetivo de estos metodos consiste en mostrar como
                // la planificacion de los task debe ser tenido en cuenta
                // el primer metodo es la forma serial. solo para comparar .
                // en la segunda forma mostramos como cuando usamos el propio thread
                // para a�adir mas tasks. eso try_put INMEDIATAMENTE crea un nuevo task.
                // esto hace que el msn sea enviado antes de que el body retorne de modo
                // que otro  thread puede robar ese task . problem!
                int n_trails = 100;
                int n_work = 100;
                tutos_17_1_serial_form453pdf(n_trails, n_work);
                tutos_17_2_loop(n_trails, n_work);
                tutos_17_3_master_thread(n_trails, n_work);
            }







            // el objetivo es que cuando un nodo produzca un task ese nodo tengo 
            // suficiente trabajo para que sea rentable ser lanzado.
            // el task debe tener mas 1ms de consumo de procesador. de lo contrario
            // hay una overhead en la planificacion inconveniente.
            // hay tres modos de afrontar el problema
           // 1.no hace nada si no produce impacto.
              //  2.unir el nodo con otros alredor para incrementar la granularidad : ed, darle mas trabajo unidolo con otros nodos.
              //   3.usar lightweight policy

            //tbb::flow::function_node <int, int, tbb::flow::lightweight>
            // indica que el body del nodo contiene poca cantidad de trabajo. el planificador debe tener en cuenta esto.
            // todos los functional nodes SOPORTAN esto(menos source_node) continue_node     function_node    input_node multifunction_node async_node
            // A lightweight node may not spawn a task to execute the body, but instead 
            //execute the body immediately inside of the try_put within the context of the calling
            //thread.This means that the overheads of spawning are removed � but there is no
             // opportunity for other threads to steal the task, so parallelism is restricted 
            void tuto_456pdf_lowgranularity_lightwieght(){
                tbb::flow::graph g;
                int cnt = 0;
    
                tbb::flow::continue_node < tbb::flow::continue_msg , tbb::flow::lightweight> continue_lowgrain(g, [](tbb::flow::continue_msg cm) {
                    std::cout << " pin  \n";
                    
                    return  tbb::flow::continue_msg {}; });
                tbb::flow::source_node<int> source_n(g, [&cnt](int & t) {
                    if (cnt < 1000) {
                        cnt++;
                        t = cnt;
                        return true;
                    }
                    else {
                        return false;
                    }
                    });
                tbb::flow::function_node <tbb::flow::continue_msg, int, tbb::flow::lightweight> fn_lowgrain(g, tbb::flow::unlimited, [](tbb::flow::continue_msg) {return 0; });
                tbb::flow::make_edge(continue_lowgrain, fn_lowgrain);
                for (size_t i = 0; i < 10; i++)
                {
                    continue_lowgrain.try_put(tbb::flow::continue_msg{});
                }
                
                g.wait_for_all();
                int jj = 0;
            }
        }

        namespace mem_usage_and_data_localityin_node{
           /* un problema es que los hnodos no iteran sobre bloques de datos contiguos y no permiten un buen uso de los caches.
                source / function / continue usan scheduler_bypass para ejecutarse : si uno de susu sucesores puede ser inmediatamente ejecutado entonces se hara.
                de modo que el trabajo con el cache que ha hcho el nodo sera rehusado, si es posible, por el siguiente nodo.No hay planificacion.
                Por eso es bueno considerar data size incluso romper data in peque�as piezas que pueden beneficiar la localidad
                a traves de scheduler bypass.
                Consideramos el problema de 16 de la transposicion de matriz.*/

            /* voy a hacer FGmsn implemento un median kernel a ver que tal sale primero lo hago a lo bestia y 
            depues lo hago de otro modo a ver*/
            
            void transpose(std::size_t N, const double *A, double * B) {
                for (size_t iy = 0; iy < N; iy++)
                {
                    for (size_t ix = 0; ix < N; ix++)
                    {
                        B[ix * N + iy] = A[iy * N + ix];
                    }

                }
            }
            void transpose_by_range(std::size_t N, const double* A, double* B, tbb::blocked_range2d<int, int> r) {
            
                int  ie =  r.rows().end(), je = r.cols().end();
                for (int i = r.rows().begin(); i < ie; ++i) {
                    for (int j = r.cols().begin(); j < je; ++j) {
                        B[j * N + i] = A[i * N + j];
                    }
                }
            }
           
            class split_left {};
            class split_right {};
            class split_none {};
            template<std::size_t N = 16>
            struct interval   {
                
                const static std::size_t grain_size_subdivision = N;
                std::tuple<int, int> startend;
                using split_tup = std::tuple<int, int, int, int>;
                interval() = default;
                template<typename ...Args>
                interval(Args...args):startend(std::forward<Args>(args)...){} 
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
                 const  auto &[start, end] = startend;
                  int mid = (end - start) / 2 +start;
                  return  std::make_tuple(start, mid, mid+1, end); 
                }
                template<  >
                decltype(auto)  split(split_left) {
                    const  auto& [start, end] = startend;
                    int mid = (end - start) / 2 - 1;
                    return  std::make_tuple(start, mid );
                }

                template<  >
                decltype(auto) split(split_right) {
                    const  auto& [start, end] = startend;
                    int mid = (end - start) / 2 - 1;
                    return  std::make_tuple(mid + 1, end);
                }

                
            };  
            template<std::size_t N  , std::size_t M  >
            struct interval2d {
                static   constexpr std::pair grain_size_subdivision = { N , M };
                using tuple_tile = std::tuple<int, int, int, int>;
                using tuple_quadtile= std::tuple<tuple_tile, tuple_tile, tuple_tile, tuple_tile>;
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
                        const auto& [yls, yle, yrs, yre] =  y.split(Split{});

                        //
                        const auto& [xls, xle, xrs, xre] = x.split(Split{});
                        // CLOCKWISE ORDER
                        tuple_tile A =   std::make_tuple(xls, yls, xle, yle);
                        tuple_tile B = std::make_tuple(xrs, yls, xre, yle);
                        tuple_tile C = std::make_tuple(xrs, yrs, xre, yre);
                        tuple_tile D = std::make_tuple(xls, yrs, xrs, yre);
                        tuple_quadtile quad  =  std::make_tuple(A, B, C, D);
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
            };
             
            //termnianr con esta salida!
            template<std::size_t N, std::size_t M  >
      std::vector<interval2d<M, N>> depth_f2d2(interval2d<M,N>   interval) {
          return {};
            }
      template<std::size_t M, std::size_t N  >
            std::vector< interval2d<M,N>>  depth_f2d(interval2d<M, N> t) {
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
                        //q.push_back(D,C,B, A);
                      /* */
                    }
                    // clock wise
                   
                }
                
                return  res;
            }
         
            template<unsigned GRAIN_SIZE>
            std::vector<interval<GRAIN_SIZE>> depth_f() {
                using interval_t = interval<GRAIN_SIZE>;
                std::vector<interval_t> q;
                q.push_back({ 0,1024-1 });
                std::vector<interval_t> res;
               while (!q.empty())
                {
                    interval i = q.back();
                    q.pop_back();
                    if (!i.is_subdivisible()) {
                        res.push_back(i);
                        continue;
                    }
                    const auto&[ls, le,rs, re ] = i.split(split_none{});
                    q.push_back({ rs,re });
                    q.push_back({ ls,le });
                } 
               return res;

            }
          
            // el codigo es casi fuerza bruta. hacemos  la transpuesta de toda la matrix de un golpe.
            // eso produce que el cache deba constantemente refrescarse  debido al enorme cantidad 
            // de datos que usamos. la idea sera hacer que sea cache friendly: disminuir los blockes
            void fig_7_9_flow_graph_par_for() {
                using t = interval2d<128, 128>;
               
                

                struct FGMsg {
                    int _N;
                    double* _a;
                    double* _b;
                    FGMsg():_a(0), _b(0), _N(0){}
                    FGMsg(int N,double* a, double* b) :_a(a), _b(b), _N(N) {}

                };
                tbb::flow::graph g;
                int cnt = 0;
                int W = 128;
                     
                std::vector<double> A(W*W, 1.0);
                std::iota(A.begin(), A.end(), 0);
                std::vector<double> B(W*W, 0);
                tbb::tick_count t0 = tbb::tick_count::now();


                tbb::flow::source_node<FGMsg > source_n(g, [&cnt, W, &A,&B](FGMsg& msg) {
                    if(cnt < 1){
                        msg = {W*W, A.data(), B.data()};
                        cnt++;
                        return true;
                    }
                    else {
                        return false;
                    }
                    });
                tbb::flow::function_node<FGMsg, FGMsg > fun_node(g, tbb::flow::unlimited, [W](const FGMsg& msg) {
                    transpose(W, msg._a, msg._b);
                    return msg; 
                    });
                tbb::flow::make_edge(source_n, fun_node);
                g.wait_for_all();

                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using  fig_7_9   TIME: " << sec << " seconds" << std::endl;
            }
            // aqui el trick es hacer un split de la matriz hasta que los blockes sean adecuados para fit en 
            // en el cache  
            void fig_7_10_flow_graph_par_for(){
                int W = 128;
                using interval2d_t = interval2d<128, 128>;
                //std::vector<interval2d_t> vv = depth_f2d(interval2d_t{ 0,0,1024 - 1,1024 - 1 });
                std::vector<interval2d_t> vv = depth_f2d(interval2d_t{ 0,0,128 - 1,128 - 1 });
              
          
             //tbb::blocked_range2d<int,int> ra()
                struct FGMsg {
                    tbb::blocked_range2d<int, int> _range;
                    int _N;
                    double* _a;
                    double* _b;
                    FGMsg() :_a(0), _b(0), _N(0), _range(tbb::blocked_range2d<int, int>(0,0,0,0)) {}
                    FGMsg(int N, double* a, double* b, tbb::blocked_range2d<int, int>  range) :_a(a), _b(b), _N(N), _range(range) {}
                };
                tbb::flow::graph g;
                int cnt = 0;
             

                std::vector<double> A(W * W, 1.0);
                std::iota(A.begin(), A.end(), 0);
                std::vector<double> B(W * W, 0);
                tbb::tick_count t0 = tbb::tick_count::now();
                tbb::flow::source_node<FGMsg > source_n(g, [&cnt, W, &A, &B,vv](FGMsg& msg) {
                    if (cnt < vv.size()) {
                        interval2d_t r = vv[cnt];
                      auto [xmin, ymin, xmax, ymax]  = r.startend;
                      /*    tbb::blocked_range2d<int, int> a = ;*/
                        msg = {   W * W, A.data(), B.data(), { xmin, xmax, ymin, ymax } };
                        cnt++;
                        return true;
                    }
                    else {
                        return false;
                    }
                    });
                tbb::flow::function_node<FGMsg, FGMsg > fun_node(g, tbb::flow::unlimited, [W](const FGMsg& msg) {
                   transpose_by_range(W, msg._a, msg._b,msg._range);
                   double f =  msg._b[2];
                   return msg;
                    });
                tbb::flow::make_edge(source_n, fun_node);
                g.wait_for_all();

                auto sec = (tbb::tick_count::now() - t0).seconds();
                std::cout << "Test using  fig_7_9_flow_graph_par_for   TIME: " << sec << " seconds" << std::endl;
            }
            
        } // mem_usage_and_data_localityin_node
        namespace PickingtheBestMessagTypeandLimitingtheNumberofMessagesinFlight {
            static inline void spinWaitForAtLeast(double sec = 0.0) {
                if (sec == 0.0) return;
                tbb::tick_count t0 = tbb::tick_count::now();
                while ((tbb::tick_count::now() - t0).seconds() < sec);
            }

          
            std::atomic<int> totalsize;
            class BigObject {
            public:
                int id;
                 

                BigObject() = default;
                BigObject(int i) :id(i) {
                    std::cout << " instantiate cpy ctor " << id << "\n";
                    totalsize.fetch_add(sizeof(BigObject));
                };
                BigObject(const BigObject& tpcpy) : id(tpcpy.id)
                {
                    //spinWaitForAtLeast(0.001);
                    //std::cout << "cpy ctor" << "\n";
                }
                ~BigObject() {
                    //totalsize-=sizeof(BigObject);
                    //std::cout << "dctr para " << id << "\n";
                }
            };
            void fig_17_12(){
                int s = sizeof BigObject;
              //    metemos y transferimos mensajes en un graph o hacemos copias y rompemos a lo largo de multiples paths.
              //    problema : consumimos mem ademas de que la localidad de mem puede verse comprometida la memoria:    puede crecer mucho!
              //    cuando los msns son pasados a los nodos algunos pueden ser copiados en buffers de nodos.
              //    pejemplo : un serial node defer el spawn de un task.esto requiere meter los msns entrantes en una queue hasta que sea legal spwan un
              //    task para que sea procesado.las copias son expensives!
              //    por eso esutil usar shader ptrs; Aqui un ejemplo!
                {
                    tbb::flow::graph g;
                    tbb::flow::function_node<BigObject, int> fn_node(g, tbb::flow::serial, [](BigObject o)->int {

                        spinWaitForAtLeast(2.);
                        std::cout << " proc serial object "  << o.id << "\n";
                        std::cout << " total size " << totalsize << "\n";
                        return 0;
                        });
                    for (int i = 0; i < 100; i++) {
                        fn_node.try_put(BigObject{ i });
                    }
                    g.wait_for_all();
                }
               
                int i = totalsize;


                totalsize = 0;
                {
                    tbb::flow::graph g;
                    tbb::flow::function_node<std::shared_ptr<BigObject>, int> fn_node(g, tbb::flow::serial, [](std::shared_ptr<BigObject>)->int {
                        return 0;
                        });  
                    for (int i = 0; i < 100; i++) {
                        fn_node.try_put(std::make_shared< BigObject>(i));
                    }
                    g.wait_for_all();

                }
                int iptr = totalsize;

            }
            tbb::atomic<int> bigObjectCount;
            int maxCount = 0;
            void fig_17_13() {
                //     hemos visto que como los nodos son mapeados a task, cuando msns
                //        llegan a functiona_nodos tasks pueden ser spawnded() o msns pueden
                //        ser buffered : debemos siempre tener en cuenta la memoria footpritn.
                //        en el ejemplo 17 - 13 vemos dos nodos  function_node.
                //        uno se comporta 
                //             serial y otro 
                //             unlimited.
                //        si hacemos un loop grande sobre el serial este nodo tiene que calcular uno a uno el task, de modo que tiene que almacenar en el buffer los msns entrantes.
                //        en el caso de unlimited es nodo spawn() un task tan pronto el msn llegue, de modo que facilmente flooding the system de tasks. (mucho mas que number w - threads).en general, el grafo consumira gran cantidad de memoria en tango que se permite entrar objs mas rapido de lo que son procesados.
                //        podemos hacer un track de objtos que estan allocated en el grafo usando aotmics

                class BigObjectfig_17_13 {
                    const int id;
                public:
                    


                    BigObjectfig_17_13():id(-1){}
                    BigObjectfig_17_13(int i) :id(i) {
                        int cnt = bigObjectCount.fetch_and_increment() + 1;
                        if (cnt > maxCount) {
                            maxCount = cnt;
                        }
                         
                    };
                    BigObjectfig_17_13(const BigObjectfig_17_13& tpcpy) : id(tpcpy.id)
                    {
                      
                    }
                   virtual  ~BigObjectfig_17_13() {
                        bigObjectCount.fetch_and_decrement();
                    }
                };
             
                using BigObjectPtr = std::shared_ptr<BigObjectfig_17_13>;
                tbb::flow::graph g;
                tbb::flow::function_node<BigObjectPtr, int> fn_serial_node(g, tbb::flow::serial, [](BigObjectPtr ptr)->int {
                    spinWaitForAtLeast(0.001);
                    return 0;
                    });
                tbb::flow::function_node<BigObjectPtr, int> fn_unlimited_node(g, tbb::flow::serial, [](BigObjectPtr ptr)->int {
                    spinWaitForAtLeast(0.001);
                    return 0;
                    });
                bigObjectCount = 0;
                for (int i = 0; i < 100; i++) {
                    fn_serial_node.try_put(std::make_shared<BigObjectfig_17_13>(i));
                    fn_unlimited_node.try_put(std::make_shared< BigObjectfig_17_13>(i));
                }
                g.wait_for_all();
                std::cout << "el numero max de objectos creados en la pipe ha sido " << maxCount << "\n";
            }
        }
    }
}

int main()
{
    gauss_main();
    examples::entry_point();
   /* examples::graphs::transposition_alg::main_tranposition<examples::graphs::transposition_alg::transposition_serial_t>();
    examples::graphs::prefixsum_alg::main_prefix_sum();
    examples::median_filter<examples::median_filter_naive>();*/
   /* examples::graphs::main_sumatable();
    tasktree::primer_intento::main();*/
    

    //examples::graphs::transposition_alg::TEST_transposition();
   
    //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::f3_10::main_start_f3_10();
    // Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::f3_10::main_start_f3_10_continue_node();
   //  Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::f3_10::main_start_f3_10_broadcast_node();
    //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::f3_10::main_start_f3_10_sequencer_node();
    //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::f3_10::main_start_f3_10_limiter_node();
    //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::f3_10::main_start_f3_10_split_node();
 //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::f3_10::main_start_f3_10_multifunction_node();
 //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::f3_10::main_start_f3_10_multifunction_node_2(); // este no va!
    //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::TUTOS::granularidad::tutos_17_serial_fg_master_fg_perworker();
   /* Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::TUTOS::mem_usage_and_data_localityin_node::fig_7_9_flow_graph_par_for();
    Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::TUTOS::mem_usage_and_data_localityin_node::fig_7_10_flow_graph_par_for();*/
    //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::TUTOS::PickingtheBestMessagTypeandLimitingtheNumberofMessagesinFlight::fig_17_12();
    //Ch3_Ch17_Flow_Graphs_Beyond_the_Basics::TUTOS::PickingtheBestMessagTypeandLimitingtheNumberofMessagesinFlight::fig_17_13();
    //Ch16_Tuning_TBB_Algorithms_Granularity_Locality_Parallelism_Determinism::BECHMARK_fig16_9_CacheOblivious();
 
    ////ch11::fig_11_5_pag_321();
    //ch11::fig_11_8_pag325();
    //ch13::fig_13_3();
   /* tbb::blocked_range<std::size_t > r(0, 100);
    while (r.is_divisible())
    {
        r.begin(), r.end() / 2;
        r = tbb::blocked_range<std::size_t >(r, tbb::split());

    }
    ch14::fig_14_04();
 */
    //int q = 1;
    
    return 0;
    
}
 
