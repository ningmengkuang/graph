/*
文件说明：
本头文件声明多项式类 Polynomial 与其配套的自由函数（求导、积分、exp / ln / sin / cos、
半在线卷积、Chirp Z 变换、Pólya 指数等）。所有运算都在模数 P 意义下进行。
实现位于 polynomial.cpp，自测入口在该文件的 OFFLINE_TEST 段内。

待办总表（每条的具体位置请搜 TODO(待确认)）：

【一、需要拍板】
1. 常量 P / g / _exp 命名不符合规范（常量应为 k + PascalCase，且 _exp 在全局作用域属于保留标识符）。
2. 类与自由函数仍在全局命名空间，规范要求包进命名空间。
3. 头文件引用用的是同目录写法 "polynomial.h"，与规范里"从工程根算起"的要求冲突。
4. assert / NDEBUG 没有按 OFFLINE_TEST 推导，提交版里断言仍然生效。
5. 旧文件 polynomial_vector.cpp 尚未删除，确认新版无误后再删。

【二、尚未完成】
1. div_brute_force / div_inverse / operator/ 只有声明没有定义，一旦被调用即链接期报错。
2. sqrt 是空壳，只返回常数多项式。
3. semi_relaxed_mult 与 semi_relaxed_mult_2 基本未跑通：g 只用到 g[0]，外层 g 副本未参与计算，
   而且会从临时多项式里读 n 个元素（可能越界）；该函数目前没有任何调用入口。

【三、逻辑可疑】
1. fragment_greater_than 返回的是迭代器比较，疑似应为 *d1_end > *d2_end；且从未被调用。
2. derivative 在 f.size() == 0 时 reserve(f.size() - 1) 会得到极大值。
3. ln 先 resize(n - 1) 再积分，n == 0 时下溢。
4. operator*= 按值返回，按惯例应返回 Polynomial &。
5. sin / cos / exp 与 <cmath> 里的同名函数靠重载与 ADL 区分，是否改名待定。
6. 截断构造 Polynomial(const Polynomial &, std::size_t) 不检查 len 是否超过 a.size()。
7. SizeType(unsigned int) 与 std::size_t 混用，n 过大或卷积长度超过 2^23 时没有任何检查。

【四、注释待填】
1. 类注释里的"不变式"三条是按现有实现推断的，需核对后改写。
2. 各函数的 @param / @returns 只填了参数名与结构性说明，语义待补。
3. 保留了原有的简写注释：推公式 / 边界 / 蝴蝶操作 / 位运算 / 自动向下取整 / g 的副本。

【五、测试覆盖】
已验证：sin / cos 全链路（exp → ln → inverse → mul_auto → NTT），与旧实现逐点一致。
未验证（main 从不触发）：square、sqrt、div_* 与 operator/、semi_relaxed_mult*、
chirp_z_transform、polya_exponential、operator*=、operator<<、fragment_greater_than。
*/

//------------------------------------------------------------------------------
// Code block: Header Guard
//------------------------------------------------------------------------------
#ifndef PROJ_POLYNOMIAL_H_
#define PROJ_POLYNOMIAL_H_

//------------------------------------------------------------------------------
// Code block: Includes
//------------------------------------------------------------------------------
#include <cstddef>
#include <iosfwd>
#include <vector>

//------------------------------------------------------------------------------
// Code block: Typedef
//------------------------------------------------------------------------------
/* 多项式系数类型：模 P 意义下的余数，取值范围 [0, P)。 */
typedef unsigned int CoefficientType;

/* 多项式长度 / 下标统一使用的整数类型别名。 */
typedef unsigned int SizeType;

//------------------------------------------------------------------------------
// Code block: Class Definition
//------------------------------------------------------------------------------
/*
    多项式类：系数按次数升序存放在 std::vector<CoefficientType> 中，下标即次数，
    所有运算在模 P 意义下进行。

    不变式：
    1. _coefficient[i] 是 x^i 项的系数，取值保证落在 [0, P)；
    2. 不自动去掉高位的零系数，size() 表示存储长度而不是次数 + 1；
    3. 空的 _coefficient 表示零多项式。
    TODO(待确认): 上面三条是我按现有实现推断的，请核对后改写。
*/
class Polynomial
{
 public:
    //--------------------------------------------------------------------------
    // Code block: Constructors & Destructor
    //--------------------------------------------------------------------------
    /* 构造零多项式（系数数组为空）。 */
    Polynomial() = default;

    /*
        由常数构造：只含常数项 num。
        @param num 常数项的取值
    */
    Polynomial(CoefficientType num);

    /*
        由系数数组构造：按给定顺序逐项作为系数。
        @param a 系数数组，a[i] 即 x^i 项的系数
    */
    Polynomial(const std::vector<CoefficientType> &a);

    /*
        截断构造：取 a 的前 len 项。
        TODO(待确认): len 大于 a.size() 时当前实现会越界读取，请确认是否要加保护。
        @param a 源多项式
        @param len 取的项数
    */
    Polynomial(const Polynomial &a, std::size_t len);

    /*
        析构函数。
        TODO(待确认): 函数体只有 _coefficient.clear()，与 std::vector 自身的析构重复。
    */
    ~Polynomial();

    //--------------------------------------------------------------------------
    // Code block: Element Access
    //--------------------------------------------------------------------------
    /* 返回系数数组的只读引用。 */
    const std::vector<CoefficientType> &coefficient() const;

    /* 返回系数数组的可写引用。 */
    std::vector<CoefficientType> &coefficient();

    /* 返回当前存储的系数个数（不是次数 + 1）。 */
    std::size_t size() const;

    /*
        返回第 id 项系数的可写引用。
        @param id 次数，要求 id < size()
    */
    CoefficientType &operator[](int id);

    /*
        返回第 id 项系数的值。
        @param id 次数，要求 id < size()
    */
    CoefficientType operator[](int id) const;

    //--------------------------------------------------------------------------
    // Code block: Arithmetic Operators
    //--------------------------------------------------------------------------
    /*
        加法：长度取两者较大值，缺项按 0 处理。
        @param other 加数
        @returns 和多项式，长度 = max(size(), other.size())
    */
    Polynomial operator+(const Polynomial &other) const;

    /*
        减法：长度取两者较大值，缺项按 0 处理。
        @param other 减数
        @returns 差多项式，长度 = max(size(), other.size())
    */
    Polynomial operator-(const Polynomial &other) const;

    /*
        乘法：两个乘数长度都不小于阈值时走 NTT，否则走朴素竖式乘法。
        @param other 乘数
        @returns 积多项式，长度 = size() + other.size() - 1
    */
    Polynomial operator*(const Polynomial &other) const;

    /*
        数乘并就地写回：每个系数乘以 x mod P。
        TODO(待确认): 复合赋值按惯例应返回 Polynomial&，这里按值返回。
        @param x 标量乘数
        @returns *this 的副本
    */
    Polynomial operator*=(const CoefficientType &x);

    /*
        数乘：每个系数乘以 x mod P；x 为 0 时返回常数多项式 0。
        @param x 标量乘数
        @returns 结果多项式
    */
    Polynomial operator*(const CoefficientType &x) const;

    //--------------------------------------------------------------------------
    // Code block: Division
    //--------------------------------------------------------------------------
    /*
        竖式除法，只返回商。
        TODO(待确认): 下面三个除法函数只有声明没有定义，一旦被调用会在链接期报未定义引用。
        @param other 除数
        @returns 商多项式
    */
    Polynomial div_brute_force(const Polynomial &other) const;

    /*
        用多项式求逆实现除法，只返回商。
        TODO(待确认): 原注释写着"似乎直接从大整数运算中搬运的,有问题"。
        @param other 除数
        @returns 商多项式
    */
    Polynomial div_inverse(const Polynomial &other) const;

    /*
        带余除法，只返回商。
        @param other 除数
        @returns 商多项式
    */
    Polynomial operator/(const Polynomial &other) const;

    //--------------------------------------------------------------------------
    // Code block: Series Operations
    //--------------------------------------------------------------------------
    /*
        多项式求逆 mod x^n。
        TODO(待确认): 请补一句所用迭代公式（牛顿迭代 / 倍增）。
        @param n 结果保留到 x^n
        @returns 逆元多项式
    */
    Polynomial inverse(const std::size_t &n) const;

    /*
        多项式开方 mod x^n。
        TODO(待确认): 目前是空壳实现，只返回常数多项式，需要补全。
        @param n 结果保留到 x^n
        @returns 平方根多项式
    */
    Polynomial sqrt(const std::size_t &n) const;

    /*
        多项式平方 mod x^n。
        @param n 结果保留到 x^n
        @returns 平方多项式
    */
    Polynomial square(const std::size_t &n) const;

    //--------------------------------------------------------------------------
    // Code block: Friend Functions
    //--------------------------------------------------------------------------
    /*
        多项式半在线卷积的入口：由卷积核 g 解出 f，满足 f = f * g mod x^n。
        TODO(待确认): 原注释写着"很难实现普适性很高的做法"；
        原签名里还预留过一个 mapping 参数（已注释掉）。
        @param g 卷积核，其长度决定 f 的长度
        @returns 解出的 f
    */
    friend Polynomial semi_relaxed_mult(const Polynomial &g);

    /*
        多项式求导。
        TODO(待确认): f.size() == 0 时 reserve(f.size() - 1) 会得到一个极大值。
        @param f 被求导的多项式
        @returns 导数，长度为 f.size() - 1
    */
    friend Polynomial derivative(const Polynomial &f);

    /*
        多项式积分。
        TODO(待确认): 原注释写"mod x^n"，但本函数没有 n 参数，请确认语义。
        @param f 被积多项式
        @returns 积分多项式，长度为 f.size() + 1
    */
    friend Polynomial integral(const Polynomial &f);

    /*
        多项式对数 ln f mod x^n。
        TODO(待确认): 原实现先把结果缩到 n - 1 再积分，n == 0 时行为未定义。
        @param f 被取对数的多项式，要求 f[0] == 1
        @param n 结果保留到 x^n
        @returns ln f mod x^n
    */
    friend Polynomial ln(const Polynomial &f, const SizeType &n);

    /*
        多项式正弦 sin f mod x^n。
        TODO(待确认): 与 <cmath> 的 ::sin 同名，靠重载与 ADL 区分，请确认是否改名。
        @param f 自变量多项式
        @param n 结果保留到 x^n
        @returns sin f mod x^n
    */
    friend Polynomial sin(const Polynomial &f, const SizeType &n);

    /*
        多项式余弦 cos f mod x^n。
        TODO(待确认): 与 <cmath> 的 ::cos 同名，同上。
        @param f 自变量多项式
        @param n 结果保留到 x^n
        @returns cos f mod x^n
    */
    friend Polynomial cos(const Polynomial &f, const SizeType &n);

    /*
        多项式指数 exp f mod x^n。
        @param f 指数上的多项式，要求 f[0] == 0
        @param n 结果保留到 x^n
        @returns exp f mod x^n
    */
    friend Polynomial exp(const Polynomial &f, const std::size_t &n);

    /*
        Chirp Z 变换：求 f 在 1, c, c^2, ..., c^(n-1) 处的值。
        @param f 被求值的多项式
        @param c 等比数列的公比
        @param n 求值点个数
        @returns 长度为 n 的点值序列
    */
    friend std::vector<CoefficientType> chirp_z_transform(const Polynomial &f,
                                                          const CoefficientType c,
                                                          const SizeType n);

    /*
        生成函数意义下的 Pólya 指数（MSET 构造）mod x^n。
        @param f 指数上的多项式
        @param n 结果保留到 x^n
        @returns Pólya 指数结果
    */
    friend Polynomial polya_exponential(const Polynomial &f, const SizeType &n);

    /*
        按 "系数1 系数2 ..." 的顺序输出，每项后跟一个空格。
        @param out 输出流
        @param a 待输出的多项式
        @returns out
    */
    friend std::ostream &operator<<(std::ostream &out, const Polynomial &a);

 private:
    //--------------------------------------------------------------------------
    // Code block: Data Members
    //--------------------------------------------------------------------------
    /* 系数数组：_coefficient[i] 为 x^i 项的系数，取值 [0, P)。 */
    std::vector<CoefficientType> _coefficient;

    //--------------------------------------------------------------------------
    // Code block: Private Static Helpers
    //--------------------------------------------------------------------------
    /*
        初始化 NTT 用的位逆序置换表与两级旋转因子表。
        @param len_log2 变换长度取 2 的幂后的指数，即 len = 2^len_log2
        @param rev 输出参数，长度 len 的位逆序置换表；调用前必须为 nullptr
        @param w 输出参数，w[0] 为正变换、w[1] 为逆变换的旋转因子表；调用前必须为 nullptr
        @returns 无（rev、w 由调用方负责 delete[]）
    */
    static void init_ntt(const SizeType len_log2, SizeType *&rev, CoefficientType *w[2]);

    /*
        对 a[0, a_size) 做长度为 2^len_log2 的 NTT 或 INTT，不足 len 的部分补 0。
        @param a 输入系数序列的起始迭代器
        @param len_log2 变换长度取 2 的幂后的指数
        @param a_size 输入有效长度
        @param rev 位逆序置换表
        @param w 旋转因子表，正变换传 w[0]、逆变换传 w[1]
        @returns 长度为 len 的点值序列
    */
    static std::vector<CoefficientType> ntt(std::vector<CoefficientType>::const_iterator a,
                                            const SizeType len_log2, const SizeType a_size,
                                            const SizeType rev[], const CoefficientType w[]);

    /*
        把 b[0, b_size) 逐项加到 a[0, b_size) 上（mod P）。
        @param a 被加数序列的起始迭代器
        @param b 加数序列的起始迭代器
        @param b_size 参与相加的元素个数，要求 b_size <= a 的长度
        @returns 无
    */
    static void add_equ(std::vector<CoefficientType>::iterator a,
                        std::vector<CoefficientType>::const_iterator b, const SizeType b_size);

    /*
        把 b[0, b_size) 逐项从 a[0, b_size) 中减去（mod P）。
        @param a 被减数序列的起始迭代器
        @param b 减数序列的起始迭代器
        @param b_size 参与相减的元素个数，要求 b_size <= a 的长度
        @returns 无
    */
    static void sub_equ(std::vector<CoefficientType>::iterator a,
                        std::vector<CoefficientType>::const_iterator b, const SizeType b_size);

    /*
        比较两个系数片段的大小：先比长度，再从高位向低位逐项比较。
        TODO(待确认): 目前实现里比较的是迭代器本身，疑似笔误；且该函数是唯一没有用到
        类成员的成员函数，可能应当改成 static。请核对语义后再改。
        @param d1_begin 第一个片段的起始迭代器
        @param d1_end 第一个片段的终止迭代器
        @param d2_begin 第二个片段的起始迭代器
        @param d2_end 第二个片段的终止迭代器
        @returns 第一个片段大于第二个片段时返回 true
    */
    bool fragment_greater_than(std::vector<CoefficientType>::iterator d1_begin,
                               std::vector<CoefficientType>::iterator d1_end,
                               std::vector<CoefficientType>::iterator d2_begin,
                               std::vector<CoefficientType>::iterator d2_end);

    /*
        乘法：朴素竖式乘法。
        @param a 被乘数序列的起始迭代器
        @param b 乘数序列的起始迭代器
        @param a_size 被乘数长度
        @param b_size 乘数长度
        @returns 乘积多项式，长度为 a_size + b_size - 1
    */
    static Polynomial mul_brute_force(std::vector<CoefficientType>::const_iterator a,
                                      std::vector<CoefficientType>::const_iterator b,
                                      const SizeType a_size, const SizeType b_size);

    /*
        乘法：快速数论变换。
        @param a 被乘数序列的起始迭代器
        @param b 乘数序列的起始迭代器
        @param n 被乘数长度
        @param m 乘数长度
        @returns 乘积多项式，长度为 n + m - 1
    */
    static Polynomial mul_ntt(std::vector<CoefficientType>::const_iterator a,
                              std::vector<CoefficientType>::const_iterator b, const SizeType n,
                              const SizeType m);

    /*
        乘法：综合以上两种算法的统一入口。
        @param a 被乘数序列的起始迭代器
        @param b 乘数序列的起始迭代器
        @param a_size 被乘数长度
        @param b_size 乘数长度
        @returns 乘积多项式
    */
    static Polynomial mul_auto(std::vector<CoefficientType>::const_iterator a,
                               std::vector<CoefficientType>::const_iterator b,
                               const SizeType a_size, const SizeType b_size);

    /*
        多项式半在线卷积的分治过程：实现 f[...] = f[...] * g[...] + h[...] mod (x^n)，
        采用 2 路分治 NTT 的迭代写法。
        TODO(待确认): 当前实现里 g 只用到 g[0]，外层构造的 g 副本也没有参与计算，疑似未完成。
        @param f 输出序列的起始迭代器，长度 n
        @param g 卷积核的起始迭代器
        @param h 右端项的起始迭代器
        @param n 当前区间长度
        @param id 当前区间左端点
        @returns 无
    */
    static void semi_relaxed_mult_2(std::vector<CoefficientType>::iterator f,
                                    std::vector<CoefficientType>::const_iterator g,
                                    std::vector<CoefficientType>::iterator h, const SizeType n,
                                    const SizeType id);
};

#endif  // PROJ_POLYNOMIAL_H_
