/*
 *  C++ runtime symbols that libpgf references and not every solver exports. A
 *  side module whose imports are not all resolved never instantiates at all -
 *  the filter simply never registers - so they are defined here.
 *  libcharls and libape carry the same pair of workarounds.
 */

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <stdlib.h>
#include <new>

/* The object that new(std::nothrow) names. It is data, so it has to be resolved
 * when the module is loaded, and the minimal solvers do not export it: without
 * a definition here the module does not load on them, unless the optimiser
 * happens to drop the reference. */
const std::nothrow_t std::nothrow{};

/* libpgf allocates its subband buffers with new(std::nothrow)[] and checks the
 * result, which is exactly the contract implemented here. */
void *operator new[](std::size_t size, const std::nothrow_t &) noexcept
{
	return std::malloc(size);
}

void operator delete[](void *p, const std::nothrow_t &) noexcept
{
	std::free(p);
}

/* div() is not among the libc functions mm_solver_minimal_1.0.1 exports, and libpgf
 * reaches it through PGFimage.cpp. */
extern "C" div_t div(int numer, int denom)
{
	div_t r;
	r.quot = numer / denom;
	r.rem = numer % denom;
	return r;
}

extern "C" void __cxa_throw(void *thrown, void *type, void (*destructor)(void *))
{
	(void)thrown;
	(void)type;
	(void)destructor;
	/* Real unwinding would need the exception machinery the solver does not
	 * export, so a throw is fatal to the module rather than recoverable. In
	 * practice libpgf only throws on malformed input, and pgf_decode.cpp
	 * rejects anything that is not a PGF stream before it opens the image, so
	 * the common "wrong file type" case never reaches this point. */
	std::fprintf(stderr, "[PGFDec] libpgf threw an exception - aborting\n");
	std::abort();
}
