ConsoleApplicationTbbOld2020 : L495
TODO: una lista de n elementos dividimos la lista en n partes. sumamos localmente las partes y hacemos la suma al final.
        // usar las tres tecnicas
        // hacer un bounding box  dividir el espacio solo al principio etc...hacer un build bvh vaya
TODO:hacer decomposicion en LU usando algo parecido a lo de forward substitution
TODO: como cambiar la configuracion de un graph.
por ejemplo task_arena  , task_scheduler

TODO: hacer sume area table usando graph nodes








pq hacer:
https://stackoverflow.com/questions/16557690/no-speedup-achieved-using-parallel-scan-component-of-intel-thread-building-block
I hoisted the read of r.end() into a local variable before the loop, like this:

int rend = r.end();
for( int i=r.begin(); i<rend; ++i )

Doing so helps the compiler generate better code because it knows that rend is loop-invariant. Without the hoisting, 
the compiler has to assume that writes to y[i] might overwrite the field of r that r.end() reads. 
It might help to similarly hoist the reads of fields x and y into local variables,
though the compiler should be able to tell from type-based alias disambiguation that the writes to y[i] do not affect those fields.


The rule of three/five/zero
The rule of three/five/zero
The rule of three/five/zero!!!!

https://en.cppreference.com/w/cpp/language/rule_of_three#Rule_of_five


	// https://en.wikipedia.org/wiki/Prefix_sum
		 //https://www.cs.utexas.edu/~rossbach/cs380p-fall2019/lab/prefix-sum-pthreads-cs380p.html




constructor clase base
https://stackoverflow.com/questions/8093882/using-c-base-class-constructors

struct B2 {
    B2(int = 13, int = 42);
};
struct D2 : B2 {
    using B2::B2;
// The set of inherited constructors is
// 1. B2(const B2&)
// 2. B2(B2&&)
// 3. B2(int = 13, int = 42)
// 4. B2(int = 13)
// 5. B2()

// D2 has the following constructors:
// 1. D2()
// 2. D2(const D2&)
// 3. D2(D2&&)
// 4. D2(int, int) <- inherited
// 5. D2(int) <- inherited
};



notas sobre gauss
https://blog.ivank.net/fastest-gaussian-blur.html
https://gist.github.com/rontrek/88de2452cd9fabde439713f61ec2aa32
http://www.songho.ca/dsp/convolution/convolution.html
https://github.com/TheRealMJP/BakingLab/blob/6677ddbd5f90a0548e74647dd37753b2858f376d/BakingLab/PostProcessing.hlsl#L32