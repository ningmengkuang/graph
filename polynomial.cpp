/*
文件说明：
Polynomial 及其配套自由函数的实现，以及本地自测入口。
除非特别说明，所有运算都在模 P 意义下进行。
待确认事项与未完成代码的总表见 polynomial.h 的文件头注释。

TODO(待确认): 下面三个全局常量 P / g / _exp 的命名不符合规范（常量应为 k + PascalCase，
其中 _exp 在全局作用域属于保留标识符），按约定由你自己修改，这里只做标记。
*/

//------------------------------------------------------------------------------
// Code block: Includes
//------------------------------------------------------------------------------
#include "polynomial.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

//------------------------------------------------------------------------------
// Code block: Configuration Macros
//------------------------------------------------------------------------------
/* 总开关宏：定义 OFFLINE_TEST 表示本地离线调试模式，保留自测 main 与调试相关代码；
   提交整个工程时不定义它，自测代码即全部失效化。 */
#define OFFLINE_TEST

//------------------------------------------------------------------------------
// Code block: Constants
//------------------------------------------------------------------------------
/* 模数：998244353 = 7 * 17 * 2^23 + 1，原根为 3 */
const static CoefficientType P = 998244353;
/* 模 P 的一个原根 */
const static CoefficientType g = 15311432;
/* P - 1 中 2 的幂次：P = 7 * 17 * 2^_exp + 1 */
const static CoefficientType _exp = 23;

/* 两个乘数长度都不小于该值时走 NTT，否则走朴素乘法 */
constexpr SizeType kBruteForceThreshold = 16;

/* i 在模 P 意义下的表示（四次单位根） */
constexpr CoefficientType kOmega4 = 86583718;

/* 2 在模 P 意义下的逆元 */
constexpr CoefficientType kInv2 = 499122177;

//------------------------------------------------------------------------------
// Code block: Modular Arithmetic Helpers
//------------------------------------------------------------------------------
namespace
{
/* 返回 (x + y) mod P。 */
constexpr CoefficientType add_mod(CoefficientType x, CoefficientType y)
{
    return (x + y) % P;
}

/* 返回 (x - y) mod P。 */
constexpr CoefficientType sub_mod(CoefficientType x, CoefficientType y)
{
    return add_mod(x, P - y);
}

/* 返回 (x * y) mod P。 */
constexpr CoefficientType mul_mod(CoefficientType x, CoefficientType y)
{
    return static_cast<CoefficientType>((static_cast<unsigned long long>(x)
                                         * static_cast<unsigned long long>(y))
                                        % static_cast<unsigned long long>(P));
}

/* 快速幂：返回 a^b mod P。 */
constexpr CoefficientType power(CoefficientType a, SizeType b)
{
    CoefficientType ans = 1;
    while (b > 0)
    {
        if (b & 1U)
        {
            ans = mul_mod(ans, a);
        }
        b >>= 1U;
        a = mul_mod(a, a);
    }
    return ans;
}

/* 返回 x / y mod P，要求 y != 0。 */
constexpr CoefficientType div_mod(CoefficientType x, CoefficientType y)
{
    return mul_mod(x, power(y, P - 2));
}

/* 返回满足 2^ans >= x 的最小 ans（即不小于 x 的最小 2 的幂的指数）。 */
SizeType log2_ceil(SizeType x)
{
    SizeType ans = static_cast<SizeType>(std::log2(x)); // 自动向下取整
    while ((1ULL << ans) < x)
    {
        ++ans;
    }
    return ans;
}
}  // namespace

//------------------------------------------------------------------------------
// Code block: Polynomial — Constructors & Destructor
//------------------------------------------------------------------------------
Polynomial::Polynomial(CoefficientType num)
{
    _coefficient.push_back(num);
}

Polynomial::Polynomial(const std::vector<CoefficientType> &a)
{
    _coefficient = a;
}

Polynomial::Polynomial(const Polynomial &a, std::size_t len)
{
    _coefficient.reserve(len);
    for (std::size_t i = 0; i != len; ++i)
    {
        _coefficient.push_back(a[i]);
    }
}

Polynomial::~Polynomial()
{
    _coefficient.clear();
}

//------------------------------------------------------------------------------
// Code block: Polynomial — Element Access
//------------------------------------------------------------------------------
const std::vector<CoefficientType> &Polynomial::coefficient() const
{
    return _coefficient;
}

std::vector<CoefficientType> &Polynomial::coefficient()
{
    return _coefficient;
}

std::size_t Polynomial::size() const
{
    return _coefficient.size();
}

CoefficientType &Polynomial::operator[](int id)
{
    return _coefficient[id];
}

CoefficientType Polynomial::operator[](int id) const
{
    return _coefficient[id];
}

//------------------------------------------------------------------------------
// Code block: Polynomial — Arithmetic Operators
//------------------------------------------------------------------------------
Polynomial Polynomial::operator+(const Polynomial &other) const
{
    Polynomial result;
    const std::size_t len = std::max(_coefficient.size(), other.size());
    result._coefficient.reserve(len);
    for (SizeType i = 0; i < len; ++i)
    {
        const CoefficientType lhs = (i < _coefficient.size() ? _coefficient[i] : 0);
        const CoefficientType rhs = (i < other.size() ? other[i] : 0);
        result._coefficient.push_back(add_mod(lhs, rhs));
    }
    return result;
}

Polynomial Polynomial::operator-(const Polynomial &other) const
{
    Polynomial result;
    const std::size_t len = std::max(_coefficient.size(), other.size());
    result._coefficient.reserve(len);
    for (SizeType i = 0; i < len; ++i)
    {
        const CoefficientType lhs = (i < _coefficient.size() ? _coefficient[i] : 0);
        const CoefficientType rhs = (i < other.size() ? other[i] : 0);
        result._coefficient.push_back(sub_mod(lhs, rhs));
    }
    return result;
}

Polynomial Polynomial::operator*(const Polynomial &other) const
{
    if (std::min(other.size(), _coefficient.size()) >= kBruteForceThreshold)
    {
        return mul_ntt(_coefficient.begin(), other._coefficient.begin(), size(), other.size());
    }
    return mul_brute_force(_coefficient.begin(), other._coefficient.begin(), size(), other.size());
}

Polynomial Polynomial::operator*=(const CoefficientType &x)
{
    for (SizeType i = 0; i != _coefficient.size(); ++i)
    {
        _coefficient[i] = mul_mod(_coefficient[i], x);
    }
    return *this;
}

Polynomial Polynomial::operator*(const CoefficientType &x) const
{
    if (x == 0)
    {
        return Polynomial(0);
    }
    Polynomial ans;
    ans._coefficient.reserve(_coefficient.size());
    for (SizeType i = 0; i != _coefficient.size(); ++i)
    {
        ans._coefficient.push_back(mul_mod(_coefficient[i], x));
    }
    return ans;
}

//------------------------------------------------------------------------------
// Code block: Polynomial — Series Operations
//------------------------------------------------------------------------------
Polynomial Polynomial::inverse(const std::size_t &n) const
{
    std::size_t len = 1;
    Polynomial ans(div_mod(1, _coefficient[0]));
    while (len < n)
    {
        ans = ans * 2
              - mul_auto((ans * ans)._coefficient.begin(), _coefficient.begin(), len * 2 - 1,
                         std::min(len << 1, size()));
        len <<= 1;
        ans._coefficient.resize(len);
    }
    ans._coefficient.resize(n);
    return ans;
}

Polynomial Polynomial::sqrt(const std::size_t &n) const
{
    std::size_t len = n;
    Polynomial ans(len);
    return ans;
}

Polynomial Polynomial::square(const std::size_t &n) const
{
    Polynomial ans = mul_auto(_coefficient.begin(), _coefficient.begin(),
                              std::min(n, _coefficient.size()),
                              std::min(n, _coefficient.size()));
    ans._coefficient.resize(n, 0);
    return ans;
}

//------------------------------------------------------------------------------
// Code block: Polynomial — Private Helpers
//------------------------------------------------------------------------------
void Polynomial::add_equ(std::vector<CoefficientType>::iterator a,
                         std::vector<CoefficientType>::const_iterator b, const SizeType b_size)
{
    for (SizeType i = 0; i != b_size; ++i)
    {
        *(a + i) = add_mod(*(a + i), *(b + i));
    }
}

void Polynomial::sub_equ(std::vector<CoefficientType>::iterator a,
                         std::vector<CoefficientType>::const_iterator b, const SizeType b_size)
{
    for (SizeType i = 0; i != b_size; ++i)
    {
        *(a + i) = sub_mod(*(a + i), *(b + i));
    }
}

bool Polynomial::fragment_greater_than(std::vector<CoefficientType>::iterator d1_begin,
                                       std::vector<CoefficientType>::iterator d1_end,
                                       std::vector<CoefficientType>::iterator d2_begin,
                                       std::vector<CoefficientType>::iterator d2_end)
{
    if (d1_end - d1_begin != d2_end - d2_begin)
    {
        return d1_end - d1_begin > d2_end - d2_begin;
    }
    do
    {
        d1_end--;
        d2_end--;
        if (*d1_end != *d2_end)
        {
            // TODO(待确认): 这里比较的是迭代器本身，疑似应为 *d1_end > *d2_end。
            return d1_end > d2_end;
        }
    } while (d1_end != d1_begin && d2_end != d2_begin);
    return false;
}

Polynomial Polynomial::mul_brute_force(std::vector<CoefficientType>::const_iterator a,
                                       std::vector<CoefficientType>::const_iterator b,
                                       const SizeType a_size, const SizeType b_size)
{
    Polynomial result;
    const SizeType ans_size = a_size + b_size - 1;
    result._coefficient.reserve(ans_size);
    for (SizeType i = 0; i != ans_size; ++i)
    {
        CoefficientType cur_bit = 0;
        const SizeType j_begin = (SizeType)std::max(((long long)i - (long long)b_size + 1), 0LL);
        const SizeType j_end = std::min(a_size, i + 1);
        for (SizeType j = j_begin; j < j_end; ++j)
        {
            cur_bit = add_mod(cur_bit, mul_mod(a[j], b[i - j]));
        }
        result._coefficient.push_back(cur_bit);
    }
    return result;
}

Polynomial Polynomial::mul_ntt(std::vector<CoefficientType>::const_iterator a,
                               std::vector<CoefficientType>::const_iterator b, const SizeType n,
                               const SizeType m)
{
    SizeType *rev = nullptr;
    CoefficientType *w[2] = {};
    const SizeType len_log2 = log2_ceil(n + m - 1);
    init_ntt(len_log2, rev, w);
    std::vector<CoefficientType> a_point_value = ntt(a, len_log2, n, rev, w[0]);
    std::vector<CoefficientType> b_point_value = ntt(b, len_log2, m, rev, w[0]);

    const SizeType len = (SizeType)(1ULL << len_log2);
    for (SizeType i = 0; i != len; ++i)
    {
        a_point_value[i] = mul_mod(a_point_value[i], b_point_value[i]);
    }
    Polynomial result(ntt(a_point_value.begin(), len_log2, len, rev, w[1]));
    const CoefficientType len_inv = power(len, P - 2);
    result._coefficient.resize(n + m - 1);
    for (SizeType i = 0; i != result._coefficient.size(); ++i)
    {
        // TODO(待确认): 原注释写"多变量"，与这里的点值乘逆元对不上，请核对。
        result[i] = mul_mod(result[i], len_inv);
    }
    delete[] rev;
    delete[] w[0];
    delete[] w[1];
    return result;
}

Polynomial Polynomial::mul_auto(std::vector<CoefficientType>::const_iterator a,
                                std::vector<CoefficientType>::const_iterator b,
                                const SizeType a_size, const SizeType b_size)
{
    if (std::min(a_size, b_size) >= kBruteForceThreshold)
    {
        return mul_ntt(a, b, a_size, b_size);
    }
    return mul_brute_force(a, b, a_size, b_size);
}

void Polynomial::semi_relaxed_mult_2(std::vector<CoefficientType>::iterator f,
                                     std::vector<CoefficientType>::const_iterator g,
                                     std::vector<CoefficientType>::iterator h, const SizeType n,
                                     const SizeType id)
{
    if (n == 1)
    {
        *(f + id) = div_mod(*(h + id), sub_mod(1, *g));
    }
    else
    {
        semi_relaxed_mult_2(f, g, h, n >> 1, id);
        // TODO(待确认): 这里从临时多项式里读 n 个元素，其实际长度可能不足 n。
        add_equ(h + id, mul_auto(f + id, g, n >> 1, n)._coefficient.begin(), n);
        sub_equ(h + id, f + id, n >> 1);
        semi_relaxed_mult_2(f, g, h, n >> 1, id + (n >> 1));
    }
}

void Polynomial::init_ntt(const SizeType len_log2, SizeType *&rev, CoefficientType *w[2])
{
    assert(rev == nullptr);
    assert(w[0] == nullptr);
    assert(w[1] == nullptr);
    const SizeType len = (SizeType)(1ULL << len_log2); // len < P
    w[0] = new CoefficientType[len_log2];
    w[1] = new CoefficientType[len_log2];
    rev = new SizeType[len];
    assert(w[0] != nullptr);
    assert(w[1] != nullptr);
    assert(rev != nullptr);
    rev[0] = 0;
    for (SizeType j = 1; j < len; ++j)
    {
        rev[j] = (rev[j >> 1] >> 1) + (len >> 1) * (j & 1);
    }
    w[0][0] = power(g, (SizeType)(1ULL << (_exp - len_log2))); // 位运算
    for (SizeType j = 1; j < len_log2; ++j)
    {
        w[0][j] = mul_mod(w[0][j - 1], w[0][j - 1]);
    }
    w[1][0] = power(w[0][0], P - 2);
    for (SizeType j = 1; j < len_log2; ++j)
    {
        w[1][j] = mul_mod(w[1][j - 1], w[1][j - 1]);
    }
}

std::vector<CoefficientType> Polynomial::ntt(std::vector<CoefficientType>::const_iterator a,
                                             const SizeType len_log2, const SizeType a_size,
                                             const SizeType rev[], const CoefficientType w[])
{
    const SizeType len = (SizeType)(1ULL << len_log2);
    std::vector<CoefficientType> ans((std::size_t)len);

    for (SizeType i = 0; i != a_size; ++i)
    {
        ans[rev[i]] = a[i];
    }
    for (SizeType i = a_size; i != len; ++i)
    {
        ans[rev[i]] = 0;
    }

    for (SizeType step = 1, step_log2 = 0; step < len; step <<= 1, ++step_log2) // 边界
    {
        const CoefficientType w_1 = w[len_log2 - step_log2 - 1]; // 推公式 w_1 = e^(2\pi i)/step
        for (SizeType i = 0; i < len; i += (step << 1))           // 括号可不加
        {
            CoefficientType w_k = 1;
            for (SizeType j = 0; j != step; ++j)
            {
                const CoefficientType a1 = ans[i + j];
                const CoefficientType a2 = mul_mod(ans[i + step + j], w_k); // 蝴蝶操作
                ans[i + j] = add_mod(a1, a2);
                ans[i + step + j] = sub_mod(a1, a2);
                w_k = mul_mod(w_k, w_1); // 推公式
            }
        }
    }

    return ans;
}

//------------------------------------------------------------------------------
// Code block: Free Functions — Implementation
//------------------------------------------------------------------------------
Polynomial derivative(const Polynomial &f)
{
    Polynomial ans;
    ans._coefficient.reserve(f.size() - 1);
    for (std::size_t i = 1; i != f.size(); ++i)
    {
        ans._coefficient.push_back(mul_mod(f[i], i));
    }
    return ans;
}

Polynomial integral(const Polynomial &f)
{
    Polynomial ans(0);
    ans._coefficient.reserve(f.size() + 1);
    for (std::size_t i = 0; i != f.size(); ++i)
    {
        ans._coefficient.push_back(div_mod(f[i], i + 1));
    }
    return ans;
}

Polynomial exp(const Polynomial &f, const std::size_t &n)
{
    std::size_t len = 1;
    Polynomial ans(1);
    while (len < n)
    {
        len <<= 1;
        Polynomial tmp(f, std::min(f.size(), len));
        if (tmp.size() < len)
        {
            tmp._coefficient.resize(len, 0);
        }
        tmp[0] = add_mod(tmp[0], 1);
        Polynomial::sub_equ(tmp._coefficient.begin(), ln(ans, len)._coefficient.begin(), len);
        ans = ans * tmp;
        ans._coefficient.resize(len);
    }
    ans._coefficient.resize(n);
    return ans;
}

Polynomial ln(const Polynomial &f, const SizeType &n)
{
    Polynomial ans = derivative(f) * f.inverse(n);
    ans._coefficient.resize(n - 1);
    return integral(ans);
}

Polynomial sin(const Polynomial &f, const SizeType &n)
{
    Polynomial p1 = exp(f * kOmega4, n);
    Polynomial p2 = exp(f * (P - kOmega4), n);
    return (p2 - p1) * mul_mod(kInv2, kOmega4);
}

Polynomial cos(const Polynomial &f, const SizeType &n)
{
    Polynomial p1 = exp(f * kOmega4, n);
    Polynomial p2 = exp(f * (P - kOmega4), n);
    return (p1 + p2) * kInv2;
}

Polynomial polya_exponential(const Polynomial &f, const SizeType &n)
{
    Polynomial ans;
    ans._coefficient.resize(n, 0);
    for (SizeType i = 1; i != f.size(); ++i)
    {
        for (SizeType j = 1; j * i < n; ++j)
        {
            ans[i * j] = add_mod(ans[i * j], div_mod(f[i], j));
        }
    }
    ans = exp(ans, n);
    return ans;
}

std::vector<CoefficientType> chirp_z_transform(const Polynomial &f, const CoefficientType c,
                                               const SizeType n)
{
    const CoefficientType inv_c = power(c, P - 2);
    const SizeType m = f.size();
    Polynomial g, h;
    g._coefficient.resize(n + m - 1);
    // binomial coefficient
    CoefficientType bino = power(inv_c, (unsigned long long)(m - 1) * m / 2);
    for (SizeType i = 0; i != n + m - 1; ++i)
    {
        g[i] = bino;
        if (i < m)
        {
            bino = mul_mod(bino, power(c, m - 1 - i));
        }
        else
        {
            bino = mul_mod(bino, power(inv_c, i - m + 1));
        }
    }
    h._coefficient.resize(m);
    bino = 1;
    for (SizeType i = 0; i != m; ++i)
    {
        h[i] = mul_mod(f[i], bino);
        bino = mul_mod(bino, power(c, i + 1));
    }
    h = h * g;
    std::vector<CoefficientType> ans(n);
    bino = 1;
    for (SizeType i = m - 1; i != m + n - 1; ++i)
    {
        ans[i - m + 1] = mul_mod(bino, h[i]);
        bino = mul_mod(bino, power(c, i - m + 1));
    }
    return ans;
}

Polynomial semi_relaxed_mult(const Polynomial &g)
{
    const SizeType n = g.size();
    const SizeType len_log2 = log2_ceil(n);
    const SizeType len = (SizeType)(1ULL << len_log2);

    Polynomial h(1);
    Polynomial g_copy(g); // g 的副本
    Polynomial f;
    h._coefficient.resize(len, 0);
    f._coefficient.resize(len, 0);
    g_copy._coefficient.resize(len, 0);

    // TODO(待确认): 这里传的是 g 而不是上面的 g_copy，
    // g_copy 构造后只被 resize / clear，未参与计算。
    Polynomial::semi_relaxed_mult_2(f._coefficient.begin(), g._coefficient.begin(),
                                     h._coefficient.begin(), len, 0);
    f._coefficient.resize(n);

    g_copy._coefficient.clear();
    h._coefficient.clear();
    return f;
}

std::ostream &operator<<(std::ostream &out, const Polynomial &a)
{
    if (a._coefficient.size() == 0)
    {
        return out;
    }
    for (SizeType i = 0; i != a._coefficient.size(); ++i)
    {
        out << a._coefficient[i] << " ";
    }
    return out;
}

//------------------------------------------------------------------------------
// Code block: Main Function
//------------------------------------------------------------------------------
/*
    单模块自测入口：仅当定义了 OFFLINE_TEST 时参与编译。
    输入格式：n type 后跟 n 个系数；type == 0 输出 sin f，否则输出 cos f。
    @returns 进程退出码
*/
#ifdef OFFLINE_TEST
int main()
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);
    std::cout.tie(nullptr);
    int type, n;
    std::cin >> n >> type;
    Polynomial f;
    f.coefficient().resize(n);
    for (int i = 0; i != n; ++i)
    {
        std::cin >> f[i];
    }
    if (type == 0)
    {
        std::cout << sin(f, n);
    }
    else
    {
        std::cout << cos(f, n);
    }
    return 0;
}
#endif
