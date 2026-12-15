
# python -m pytest performance_test.py

import os
import sys
import time

import pytest

from testutils import cppcheck



@pytest.mark.timeout(10)
def test_slow_array_many_floats(tmpdir):
    # 11649
    # cppcheck valueflow takes a long time when an array has many floats
    filename = os.path.join(tmpdir, 'hang.c')
    with open(filename, 'wt') as f:
        f.write("const float f[] = {\n")
        for _ in range(20000):
            f.write('    13.6f,\n')
        f.write("};\n")
    cppcheck([filename]) # should not take more than ~1 second


@pytest.mark.timeout(10)
def test_slow_array_many_strings(tmpdir):
    # 11901
    # cppcheck valueflow takes a long time when analyzing a file with many strings
    filename = os.path.join(tmpdir, 'hang.c')
    with open(filename, 'wt') as f:
        f.write("const char *strings[] = {\n")
        for _ in range(20000):
            f.write('    "abc",\n')
        f.write("};\n")
    cppcheck([filename]) # should not take more than ~1 second


@pytest.mark.timeout(10)
def test_slow_long_line(tmpdir):
    # simplecpp #314
    filename = os.path.join(tmpdir, 'hang.c')
    with open(filename, 'wt') as f:
        f.write("#define A() static const int a[] = {\\\n")
        for _ in range(5000):
            f.write(" -123, 456, -789,\\\n")
        f.write("};\n")
    cppcheck([filename]) # should not take more than ~1 second


@pytest.mark.timeout(60)
def test_slow_large_constant_expression(tmpdir):
    # 12182
    filename = os.path.join(tmpdir, 'hang.c')
    with open(filename, 'wt') as f:
        f.write("""
#define FLAG1 0
#define FLAG2 0
#define FLAG3 0
#define FLAG4 0
#define FLAG5 0
#define FLAG6 0
#define FLAG7 0
#define FLAG8 0
#define FLAG9 0
#define FLAG10 0
#define FLAG11 0
#define FLAG12 0
#define FLAG13 0
#define FLAG14 0
#define FLAG15 0
#define FLAG16 0
#define FLAG17 0
#define FLAG18 0
#define FLAG19 0
#define FLAG20 0
#define FLAG21 0
#define FLAG22 0
#define FLAG23 0
#define FLAG24 0

#define maxval(x, y) ((x) > (y) ? (x) : (y))

#define E_SAMPLE_SIZE   maxval( FLAG1,                \
                                  maxval( FLAG2,      \
                                  maxval( FLAG3,      \
                                  maxval( FLAG4,      \
                                  maxval( FLAG5,      \
                                  maxval( FLAG6,      \
                                  maxval( FLAG7,      \
                                  maxval( FLAG8,      \
                                  maxval( FLAG9,      \
                                  maxval( FLAG10,     \
                                  maxval( FLAG11,     \
                                  maxval( FLAG12,     \
                                  maxval( FLAG13,     \
                                  maxval( FLAG14,     \
                                  FLAG15 ))))))))))))))

#define SAMPLE_SIZE       maxval( E_SAMPLE_SIZE,      \
                                  maxval( sizeof(st), \
                                  maxval( FLAG16,     \
                                  maxval( FLAG17,     \
                                  maxval( FLAG18,     \
                                  maxval( FLAG19,     \
                                  maxval( FLAG20,     \
                                  maxval( FLAG21,     \
                                  maxval( FLAG22,     \
                                  maxval( FLAG23,     \
                                          FLAG24 ))))))))))

typedef struct {
    int n;
} st;

x = SAMPLE_SIZE;
        """)

    cppcheck([filename])

@pytest.mark.timeout(10)
def test_slow_exprid(tmpdir):
    # 11885
    filename = os.path.join(tmpdir, 'hang.c')
    with open(filename, 'wt') as f:
        f.write("""
int foo(int a, int b)
{
#define A0(a, b)  ((a) + (b))
#define A1(a, b)  ((a) > (b)) ? A0((a) - (b), (b)) : A0((b) - (a), (a))
#define A2(a, b)  ((a) > (b)) ? A1((a) - (b), (b)) : A1((b) - (a), (a))
#define A3(a, b)  ((a) > (b)) ? A2((a) - (b), (b)) : A2((b) - (a), (a))
#define A4(a, b)  ((a) > (b)) ? A3((a) - (b), (b)) : A3((b) - (a), (a))
#define A5(a, b)  ((a) > (b)) ? A4((a) - (b), (b)) : A4((b) - (a), (a))
#define A6(a, b)  ((a) > (b)) ? A5((a) - (b), (b)) : A5((b) - (a), (a))
#define A7(a, b)  ((a) > (b)) ? A6((a) - (b), (b)) : A6((b) - (a), (a))
#define A8(a, b)  ((a) > (b)) ? A7((a) - (b), (b)) : A7((b) - (a), (a))
#define A9(a, b)  ((a) > (b)) ? A8((a) - (b), (b)) : A8((b) - (a), (a))
#define A10(a, b) ((a) > (b)) ? A9((a) - (b), (b)) : A9((b) - (a), (a))
#define A11(a, b) ((a) > (b)) ? A10((a) - (b), (b)) : A10((b) - (a), (a))
	return A8(a, b);
}
        """)

    my_env = os.environ.copy()
    my_env["DISABLE_VALUEFLOW"] = "1"
    cppcheck([filename], env=my_env)

@pytest.mark.timeout(35)
def test_stack_overflow_AST(tmpdir):
    # 14435
    filename = os.path.join(tmpdir, 'hang.cpp')
    with open(filename, 'wt') as f:
        f.write("""
#define ROW 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
#define ROW8 ROW ROW ROW ROW ROW ROW ROW ROW
#define ROW64 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8
#define ROW512 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64
#define ROW4096 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512
#define ROW32768 ROW4096 ROW4096 ROW4096 ROW4096 ROW4096 ROW4096 ROW4096 ROW4096
void f(std::vector<int>& v) {
	v = {
		ROW32768 0
	};
}
        """)

    my_env = os.environ.copy()
    my_env["DISABLE_VALUEFLOW"] = "1"
    cppcheck([filename], env=my_env)


@pytest.mark.timeout(10)
def test_slow_initlist_varchanged(tmpdir):
    # #12235
    filename = os.path.join(tmpdir, 'hang.cpp')
    with open(filename, 'wt') as f:
        f.write(r"""
                struct T {
                    int* q;
                    int nx, ny;
                };
                struct S {
                    void f();
                    int n;
                    T* p;
                };
                #define ROW 1 , 2 , 3 , 4 , 5 , 6 , 7 , 8 ,
                #define ROW4 ROW ROW ROW ROW
                #define ROW16 ROW4 ROW4 ROW4 ROW4
                #define ROW64 ROW16 ROW16 ROW16 ROW16
                #define ROW256 ROW64 ROW64 ROW64 ROW64
                #define ROW1K ROW256 ROW256 ROW256 ROW256
                #define ROW4K ROW1K ROW1K ROW1K ROW1K
                const int A[] = {
                    ROW4K
                };
                void S::f() {
                    for (int i = 0; i < n; ++i) {
                        T& t = p[i];
                        for (int y = 0; y < t.ny; y += 4) {
                            int* row0 = t.q + y * t.nx;
                            for (int x = 0; x < t.nx; x += 4) {
                                int s[16] = {};
                                memcpy(row0, &s[0], 4);
                                row0 += 4;
                            }
                        }
                    }
                }""")
    cppcheck([filename]) # should not take more than ~1 second


@pytest.mark.timeout(10)
def test_slow_many_scopes(tmpdir):
    # #12038
    filename = os.path.join(tmpdir, 'hang.cpp')
    with open(filename, 'wt') as f:
        f.write(r"""
                #define BLOCK {\
                    char buf[sizeof("x") + 5 * 3 + 16];\
                    int rc;\
                    memset(buf, cmp[0], sizeof buf);\
                    rc = sprintf(buf + 5, "x");\
                    assert(rc == sizeof("x") - 1);\
                    assert(memcmp(buf, cmp, 5) == 0);\
                    if ((rc) >= 0) {\
                        assert(memcmp(buf + 5, ("x"), (rc)) == 0);\
                        assert(buf[5 + (rc)] == '\0');\
                    }\
                    assert(memcmp(buf + 5 + (rc) + 1, cmp, 5) == 0);\
                }
                #define BLOCK2 BLOCK BLOCK
                #define BLOCK4 BLOCK2 BLOCK2
                #define BLOCK8 BLOCK4 BLOCK4
                #define BLOCK16 BLOCK8 BLOCK8
                #define BLOCK32 BLOCK16 BLOCK16
                #define BLOCK64 BLOCK32 BLOCK32
                int main() {
                    char cmp[5];
                    memset(cmp, '\376', sizeof cmp);
                    BLOCK64
                    return EXIT_SUCCESS;
                }""")
    cppcheck([filename]) # should not take more than ~1 second


@pytest.mark.skipif(sys.platform == 'darwin', reason='GitHub macOS runners are too slow')
@pytest.mark.timeout(20)
def test_crash_array_in_namespace(tmpdir):
    # 12847
    filename = os.path.join(tmpdir, 'hang.cpp')
    with open(filename, 'wt') as f:
        f.write(r"""
                #define ROW A, A, A, A, A, A, A, A,
                #define ROW8 ROW ROW ROW ROW ROW ROW ROW ROW
                #define ROW64 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8
                #define ROW512 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64
                #define ROW4096 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512
                namespace N {
                    static const char A = 'a';
                    const char a[] = {
                        ROW4096 ROW4096 ROW4096 ROW4096
                    };
                }""")
    cppcheck([filename]) # should not take more than ~5 seconds


@pytest.mark.skipif(sys.platform == 'darwin', reason='GitHub macOS runners are too slow')
@pytest.mark.timeout(30)
def test_crash_array_in_array(tmpdir):
    # 12861
    filename = os.path.join(tmpdir, 'hang.cpp')
    with open(filename, 'wt') as f:
        f.write(r"""
                #define ROW A, A, A, A, A, A, A, A,
                #define ROW8 ROW ROW ROW ROW ROW ROW ROW ROW
                #define ROW64 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8 ROW8
                #define ROW512 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64 ROW64
                #define ROW4096 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512 ROW512
                void f() {
                    static const char A = 'a';
                    const char a[] = {
                        ROW4096 ROW4096 ROW4096 ROW4096
                    };
                }""")
    cppcheck([filename])


@pytest.mark.timeout(5)
def test_slow_bifurcate(tmpdir):
    # #14134
    filename = os.path.join(tmpdir, 'hang.cpp')
    with open(filename, 'wt') as f:
        f.write(r"""
                class C {
                public:
	                enum class Status {
                		Ok,
                		Waiting,
                		Error,
                	};
                	void setStatus(Status status, const QString& text);
                	QColor m_statusColor;
                };

                template < size_t N, typename T >
                inline QDataStream& deserialize(QDataStream& in, T& value) {
                	if constexpr (N == 0) {}
                	else if constexpr (N == 1) {
                		auto& [f1] = value;
                		in >> f1;
                	}
                	else if constexpr (N == 2) {
                		auto& [f1, f2] = value;
                		in >> f1 >> f2;
                	}
                	else if constexpr (N == 3) {
                		auto& [f1, f2, f3] = value;
                		in >> f1 >> f2 >> f3;
                	}
                	else if constexpr (N == 4) {
                		auto& [f1, f2, f3, f4] = value;
                		in >> f1 >> f2 >> f3 >> f4;
                	}
                	else if constexpr (N == 5) {
                		auto& [f1, f2, f3, f4, f5] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5;
                	}
                	else if constexpr (N == 6) {
                		auto& [f1, f2, f3, f4, f5, f6] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6;
                	}
                	else if constexpr (N == 7) {
                		auto& [f1, f2, f3, f4, f5, f6, f7] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7;
                	}
                	else if constexpr (N == 8) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8;
                	}
                	else if constexpr (N == 9) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9;
                	}
                	else if constexpr (N == 10) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10;
                	}
                	else if constexpr (N == 11) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11;
	                }
                	else if constexpr (N == 12) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12;
                	}
                	else if constexpr (N == 13) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13;
                	}
                	else if constexpr (N == 14) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13 >> f14;
                	}
                	else if constexpr (N == 15) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14, f15] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13 >> f14 >> f15;
                	}
                	else if constexpr (N == 16) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14, f15, f16] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13 >> f14 >> f15 >> f16;
                	}
                	else if constexpr (N == 17) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14, f15, f16, f17] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13 >> f14 >> f15 >> f16 >> f17;
                	}
                	else if constexpr (N == 18) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14, f15, f16, f17, f18] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13 >> f14 >> f15 >> f16 >> f17 >> f18;
                	}
                	else if constexpr (N == 19) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14, f15, f16, f17, f18, f19] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13 >> f14 >> f15 >> f16 >> f17 >> f18 >> f19;
                	}
                	else if constexpr (N == 20) {
                		auto& [f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14, f15, f16, f17, f18, f19, f20] = value;
                		in >> f1 >> f2 >> f3 >> f4 >> f5 >> f6 >> f7 >> f8 >> f9 >> f10 >> f11 >> f12 >> f13 >> f14 >> f15 >> f16 >> f17 >> f18 >> f19 >> f20;
                	}
                	else {
                		static_assert (!sizeof(T), "missing implementation");
                	}
                	return in;
                }

                void C::setStatus(Status status, const QString& text) {
                	const auto& colors = Config::get().ui().colors;
                	QColor color;
                	switch (status) {
                	case Status::Ok:
                		color = colors.green;
                		break;
                	case Status::Waiting:
                		color = Qt::black;
                		break;
                	case Status::Error:
                		color = colors.red;
                		break;
	                }

                	if (m_statusColor != color) {
                		m_statusColor = color;
                	}
                }""")
    cppcheck([filename]) # should not take more than ~1 second


@pytest.mark.timeout(60)
def test_slow_many_headers(tmpdir):
    # 14113
    c_file = os.path.join(tmpdir, 'source.c')
    h_file = os.path.join(tmpdir, 'header.h')
    n_hdr = 128
    with open(c_file, 'wt') as f:
        f.write('#include "header.h"\n')
    with open(h_file, 'wt') as f:
        for i in range(n_hdr):
            f.write(f'#ifdef CONFIG{i}\n#include "header{i}.h"\n#endif\n')
    for i in range(n_hdr):
        h_file_i = os.path.join(tmpdir, f"header{i}.h")
        with open(h_file_i, 'wt') as f:
            for j in range(2048):
                f.write(f'#define MACRO{j}{(" "+str(j))*128}\n')
            f.write(f'MACRO{i}\n')
    # creating the files used for testing can be slow, so we use perf counter here instead
    start = time.perf_counter_ns()
    cppcheck(['-DCONFIG0', c_file])
    end = time.perf_counter_ns()
    assert end - start < 2 * 10**9 # max 2 sec


@pytest.mark.skipif(sys.platform == 'darwin', reason='GitHub macOS runners are too slow')
@pytest.mark.timeout(5)
def test_large_number_of_violations_and_suppressions(tmpdir):
    filename_main = os.path.join(tmpdir, 'main.c')
    # This name causes the PathMatch::match() to iterate ~70 times, which is not unrealistic for a header file placed in subdirs.
    # The number of iterations also depends on how the suppressions are written.
    header_name = 'long_filename_to_simulate_a_more_realistic_header_placed_in_subdirs.h'
    header_file = os.path.join(tmpdir, header_name)
    suppressions_file = os.path.join(tmpdir, 'suppressions.txt')

    # Create a main file that includes a header and returns 0.
    with open(filename_main, "w") as f:
        f.write(f'#include "{header_name}"\n\n')
        f.write('int main() \n')
        f.write('{\n')
        f.write('    return 0;\n')
        f.write('}\n')

    # Create a header file with macro definitions that violates misra because they start with an underscore.
    with open(header_file, "w") as f:
        f.write(f'#ifndef {header_name.upper().replace(".", "_")}\n')
        f.write(f'#define {header_name.upper().replace(".", "_")}\n')
        f.write('\n')
        for i in range(5000):
            f.write(f'#define _FOO{i} {i}\n')
        f.write('\n')
        f.write(f'#endif // {header_name.upper().replace(".", "_")}\n')

    # Create a suppressions file that suppresses the misra violation for the macros in the header file
    with open(suppressions_file, "w") as f:
        f.write(f'misra-c2012-2.5:{header_name}\n')
        f.write(f'misra-c2012-21.1:{header_name}\n')
        # Create other suppressions that don't match the file name to test that iterating the suppressions are faster with cache
        for i in range(300):
            f.write(f'misra-c2012-2.5:**/{i}/{header_name}\n')
            f.write(f'misra-c2012-21.1:**/{i}/{header_name}\n')

    cppcheck([filename_main] + ['--addon=misra.py', '--check-level=exhaustive', '--enable=all', f'--suppressions-list={suppressions_file}'])


@pytest.mark.timeout(5)
def test_slow_lifetimebound_nested_calls(tmpdir):
    # The argument was followed for the lifetimebound attribute and again for the function body
    filename = os.path.join(tmpdir, 'hang.cpp')
    expr = 'a'
    for _ in range(18):
        expr = 'pass({})'.format(expr)
    with open(filename, 'wt') as f:
        f.write("const int& pass(const int& x [[clang::lifetimebound]]) { return x; }\n")
        f.write("int f() {\n")
        f.write("    int a = 0;\n")
        f.write("    const int& r = {};\n".format(expr))
        f.write("    return r;\n")
        f.write("}\n")
    cppcheck([filename]) # should not take more than ~1 second


@pytest.mark.timeout(20)
def test_slow_ctu_header_included_by_many_files(tmpdir):
    # 15292: whole program analysis was very slow when a header with nested calls is included by many files
    with open(os.path.join(tmpdir, 'header.h'), 'wt') as f:
        f.write("inline int f0(const char *s, int i) { return s[i] - '0'; }\n")
        for level in range(1, 5):
            f.write(f'inline int f{level}(const char *s, int i) {{ return f{level - 1}(s, i) + f{level - 1}(s, i + 1); }}\n')
    files = []
    for i in range(100):
        filename = f'test{i}.cpp'
        with open(os.path.join(tmpdir, filename), 'wt') as f:
            f.write('#include "header.h"\n'
                    f'int g{i}(void) {{ return f4("0123456789abcdef", 0); }}\n')
        files.append(filename)
    build_dir = os.path.join(tmpdir, 'b1')
    os.mkdir(build_dir)
    args = ['-q', '-j2', '--max-ctu-depth=4', f'--cppcheck-build-dir={build_dir}'] + files
    ret, stdout, stderr = cppcheck(args, cwd=tmpdir) # should not take more than ~1 second
    assert ret == 0, stdout
    assert stdout == ''
    assert stderr == ''
