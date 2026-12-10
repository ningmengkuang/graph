# Python 面向对象：机制清单与落地写法

> 定位：**语言机制的参考手册**，不是成品代码。每节说明"这个特性解决什么问题、什么时候该用、
> 什么时候别用"，片段只演示语法，不构成可直接提交的实现。
>
> 与本项目的关系：`proj/graph.py` 按既定分工只做**外围**（暴力对拍 / 造数据 / 可视化 / 样式检查）。
> 算法本体仍在 `graph.h` / `graph.cpp`（性能敏感，Python 不进库）。
>
> 核验方式：Python 3.11 语义；标「3.10+」「3.12+」的是版本相关的语法糖。

---

## 0. 一页结论

1. Python 的类**只有一种**（`class`），没有 C++ 的 public/private/protected、没有重载、没有模板实例化。
   访问控制靠**命名约定 + 名字改写**，不是强制。
2. 90% 的类只需要四件事：`__init__` 建状态、普通方法改行为、`__repr__` 方便调试、
   必要时 `@property` 加校验。**先写这四个，别一上来就上继承/元类。**
3. 纯数据的类**不要手写 `__init__`/`__eq__`/`__repr__`**，用 `@dataclass`。
4. 想表达"这堆类必须实现某方法"用 `abc.ABC` + `@abstractmethod`；
   想表达"这堆类只要长得像就行"用 `typing.Protocol`（结构化子类型，不要求继承）。
5. 最常见的三个 bug：**可变默认参数**、**类属性被所有实例共享**、**重写了 `__eq__` 却忘了 `__hash__`**。
6. 类不是越多越好。图算法里"一堆静态函数 + 一个数据类"往往比分五个继承层次更好维护。

---

## 1. 最小可用类

```python
class Point:
    """二维点。"""

    def __init__(self, x: float, y: float) -> None:
        self.x = x
        self.y = y

    def norm2(self) -> float:
        return self.x * self.x + self.y * self.y
```

要点：

- `self` **不是关键字**，只是第一个形参的约定名；写成 `this` 也能跑，但没人这么写。
- 实例属性**不需要提前声明**，在 `__init__` 里第一次赋值就存在了。
  工程上建议：**所有实例属性都在 `__init__` 里赋初值**（哪怕是 `self.x = 0`），
  否则 `__slots__`、类型检查、`dataclasses.fields()` 都会出问题，读代码的人也猜不到有哪些属性。
- `__init__` 不是构造函数，只是"实例已建好后的初始化钩子"。真正的构造是 `__new__`，
  正常写业务代码永远不需要碰。

### 1.1 实例属性 vs 类属性

```python
class Counter:
    total = 0                  # 类属性：全类共享

    def __init__(self) -> None:
        self.n = 0             # 实例属性
        Counter.total += 1     # 改类属性必须走类名
```

- 读：`self.total` 能找到类属性；**写**：`self.total = 1` 会在实例上新建一个属性，
  把类属性遮住（这是"赋值即创建"的副作用，不是继承语义）。
- ⇒ **可变类属性是雷**（见 §11.2）。

---

## 2. 三种方法

| 写法 | 第一个参数 | 典型用途 |
|---|---|---|
| 普通方法 | `self` | 读写实例状态 |
| `@classmethod` | `cls` | 替代构造器（`from_file` / `from_edges`）、工厂分发 |
| `@staticmethod` | 无 | 逻辑上属于这个类、但不碰 `self`/`cls` 的工具函数 |

```python
class Matrix:
    def __init__(self, rows: list[list[int]]) -> None:
        self.rows = rows

    @classmethod
    def identity(cls, n: int) -> "Matrix":        # 替代构造器：返回 cls 实例，子类也适用
        return cls([[int(i == j) for j in range(n)] for i in range(n)])

    @staticmethod
    def is_square(m: "Matrix") -> bool:
        return all(len(r) == len(m.rows) for r in m.rows)
```

- 替代构造器用 `cls` 而不是硬写 `Matrix(...)`，子类继承后才不会莫名其妙拿到父类实例。
- `@staticmethod` 常常是**放错位置**的信号：如果它完全不依赖类，为什么不做成模块级函数？
  只有"这函数是给这个类用的、放模块里会污染命名空间"时才用。

---

## 3. 访问控制：约定，不是语法

| 写法 | 含义 | Python 实际做了什么 |
|---|---|---|
| `x` | 公开 | 无 |
| `_x` | 内部用，别碰 | 无（只是 IDE 会提示） |
| `__x` | 内部用 | **名字改写**成 `_类名__x`，防止子类意外覆盖 |
| `__x__` | 特殊方法/协议 | 无（不要自己发明） |

```python
class Account:
    def __init__(self) -> None:
        self.__balance = 0        # 实际属性名是 _Account__balance

a = Account()
a.__balance                       # AttributeError
a._Account__balance               # 0 —— 能访问，说明它只是"防止误用"而非"安全"
```

结论：**别把它当权限系统**。需要保证不变式（比如余额非负），用 `@property` 在写入点校验。

---

## 4. `@property`：校验、只读、惰性计算

```python
class Segment:
    def __init__(self, a: float, b: float) -> None:
        self._a = a
        self._b = b
        self._length: float | None = None

    @property
    def a(self) -> float:
        return self._a

    @a.setter
    def a(self, value: float) -> None:
        self._a = value
        self._length = None          # 缓存失效

    @property
    def length(self) -> float:       # 只读派生量
        if self._length is None:
            self._length = abs(self._b - self._a)
        return self._length
```

- 好处：**外部写法仍是 `seg.length`**，以后从"普通属性"升级成"计算属性"不会破坏调用方。
  所以一开始懒得写 property 也没事，需要时再加。
- 常见坑：派生量 + 可变状态 ⇒ **必须手动失效缓存**；漏一处就是脏数据。
  `functools.cached_property` 更省事，但它同样不跟踪依赖变化，且**要求实例有 `__dict__`**（`__slots__` 下不可用）。
- setter 里做校验要抛 `ValueError`，不要静默修正：

```python
    @b.setter
    def b(self, value: float) -> None:
        if value < self._a:
            raise ValueError(f"b({value}) 必须 >= a({self._a})")
        self._b = value
```

---

## 5. 常用特殊方法（dunder）

写 dunder 的原则：**让对象表现得像内建类型**，这样调用方不用记新 API。

| 想支持 | 实现 | 备注 |
|---|---|---|
| `print(obj)` / f-string | `__str__` | 面向人读 |
| 调试器里看 / `repr()` | `__repr__` | 面向复现，理想是能 `eval` 回原值；**至少要写这个** |
| `obj == other` | `__eq__` | 必须同时处理 `__hash__`（§5.1） |
| `obj < other` / `sorted()` | `__lt__` + `functools.total_ordering` | 只写 `__lt__` 和 `__eq__`，其余自动补 |
| `len(obj)` / `for x in obj` | `__len__` / `__iter__` | `__iter__` 返回迭代器，写 `yield` 最省事 |
| `obj[i]` / `obj[i] = v` | `__getitem__` / `__setitem__` | 顺便支持切片要判断 `isinstance(i, slice)` |
| `with obj:` | `__enter__` / `__exit__` | 资源释放；`__exit__` 返回 `True` 会吞异常 |
| `obj(...)` | `__call__` | 让实例可当函数用，适合"带参数的算法对象" |
| `bool(obj)` | `__bool__` | 不写就退化成"`__len__` 非零" |

### 5.1 `__eq__` 与 `__hash__` 的绑定关系

```python
class Bad:
    def __eq__(self, other: object) -> bool:
        return isinstance(other, Bad)
    # 没写 __hash__ ⇒ 类里 __hash__ 被自动置为 None ⇒ 不可放进 set / 不能当 dict 的键
```

- 规则：**可变对象定义 `__eq__` 就该不可哈希**（Python 默认就是这么做的，这是对的）；
  **不可变值对象**（如自定义的边、坐标）才 `__eq__` + `__hash__` 一起写。
- 手写 `__hash__` 时，参与 `__eq__` 的字段必须是**全部且仅**参与 `__hash__` 的字段，且这些字段不可变。

---

## 6. `@dataclass`：别手写样板

```python
from dataclasses import dataclass, field

@dataclass(frozen=True, slots=True)          # slots 需 3.10+
class Edge:
    u: int
    v: int
    w: int = 1

    def __post_init__(self) -> None:
        if self.u == self.v:
            raise ValueError("自环")
```

- 自动生成 `__init__` / `__repr__` / `__eq__`；`frozen=True` 再加 `__hash__` 并禁止赋值。
- `order=True` 自动生成比较方法（按字段顺序**字典序**比较，注意字段顺序就是语义）。
- 可变默认值必须写 `field(default_factory=list)`，写 `= []` 会直接报错（这一点 dataclass 比手写类安全）。
- `__post_init__` 是唯一能塞校验/派生计算的地方。
- **不适合** dataclass 的情况：需要复杂 `__init__` 逻辑、需要继承带默认值的字段顺序问题（会报
  "non-default argument follows default argument"）。

`typing.NamedTuple` 是另一条路：不可变、可解包、天然可哈希，字段少的小值对象（点、边）用它更轻。

---

## 7. `__slots__`：省内存、防手滑建属性

```python
class Node:
    __slots__ = ("idx", "x", "y")

    def __init__(self, idx: int, x: float, y: float) -> None:
        self.idx, self.x, self.y = idx, x, y
```

- 效果：实例没有 `__dict__`，每实例内存大幅下降，属性访问更快；**拼错属性名会立刻 AttributeError**。
- 代价：不能动态加属性；不能多继承"两个都有非空 `__slots__` 的类"；
  和 `@property` 共存时**属性名不能和 slot 名撞**（否则 setter 递归/被遮蔽）。
- 什么时候值得：对象数量 1e5 以上、字段固定（图的可视化里"节点/边的视图对象"就很典型）。
  否则别加，属于过早优化。

---

## 8. 继承：MRO、`super()`、ABC

### 8.1 `super()` 是"按 MRO 找下一个"，不是"调父类"

```python
class A:
    def f(self) -> str: return "A"

class B(A):
    def f(self) -> str: return "B" + super().f()

class C(A):
    def f(self) -> str: return "C" + super().f()

class D(B, C):
    def f(self) -> str: return "D" + super().f()

print(D().f())        # DBCA —— 顺序由 MRO 决定，不是"B 调完再跳回 A"
print([c.__name__ for c in D.__mro__])   # ['D', 'B', 'C', 'A', 'object']
```

- 菱形继承下 `super()` 保证每个类只被调一次 —— 这是它比 `A.f(self)` 唯一且重要的优势。
- 想不通时直接 `print(cls.__mro__)`，比脑补快。

### 8.2 抽象基类

```python
from abc import ABC, abstractmethod

class Layout(ABC):
    @abstractmethod
    def run(self, n: int) -> list[tuple[float, float]]:
        """返回 n 个点的坐标。"""

    def summary(self) -> str:            # 可复用的具体方法，子类不用重写
        return f"{type(self).__name__}"

class Force(Layout):
    def run(self, n: int):
        return [(0.0, 0.0)] * n
```

- 不实现 `run` 就实例化 ⇒ `TypeError: Can't instantiate abstract class`。
  这是**运行时**检查；静态检查工具也能看到。
- 抽象方法可以有实现（供 `super()` 调用），但 `@abstractmethod` 的作用只是"必须在子类覆盖"。
- 抽象基类的真正目的是**定义协议 + 复用少量公共代码**，不是"为了显得面向对象"。

---

## 9. 组合优于继承；接口用 `Protocol`

"能画的东西"这类需求，**不要**建 `Drawable` 基类让所有类去继承（会把第三方类型挡在门外）。
用结构化子类型：

```python
from typing import Protocol

class Drawable(Protocol):
    def draw(self, canvas: object) -> None: ...

def render_all(items: list[Drawable]) -> None:
    for it in items:
        it.draw(None)
```

- `Protocol` **不要求继承**，只要方法签名对得上；静态检查器（Pylance）按结构比对。
  这就是"鸭子类型的可检查版本"。
- 反过来，`Runtime_checkable` 的 `isinstance` 只检查方法**名字存在**，不检查签名，别依赖它。
- 判断口诀：**复用实现 ⇒ 继承；复用接口 ⇒ Protocol；只是"有一个" ⇒ 组合（持有成员对象）。**

---

## 10. 代码组织：模块、包、循环导入

- **一个文件 = 一个模块**，`import graph` 导入的是 `graph.py` 里的顶层名字。
  文件名就是命名空间，**不需要**再把所有东西塞进一个大类来"封装"。
- **一个目录 = 一个包**（有 `__init__.py` 才是常规包；命名空间包可省，但本项目别用这套）。
- 循环导入的成因几乎总是：**A 的顶层 import 了 B，B 的顶层又 import 了 A**。三种解法按优先级：
  1. 把共用的类型/基类抽到第三个模块（最干净）；
  2. 把 `import` 放进函数体内（延迟到调用时）；
  3. `if TYPE_CHECKING:` 下写仅注解用的 import（配合 `from __future__ import annotations`）。
- `__init__.py` 只做"导出面"，不要在里写有副作用的初始化代码（打印、读文件、建连接）。

---

## 11. 常见陷阱

### 11.1 可变默认参数

```python
class Bad:
    def __init__(self, items: list[int] = []) -> None:   # 默认值只求值一次！
        self.items = items

class Good:
    def __init__(self, items: list[int] | None = None) -> None:
        self.items = [] if items is None else list(items)
```

默认值在**函数定义时**求值一次，所有实例共享同一个 list。这是 Python 最经典的坑。
`dataclass` 用 `field(default_factory=...)` 正是为了绕开它。

### 11.2 类属性共享可变对象

```python
class Registry:
    edges: list[tuple[int, int]] = []     # 所有实例共用
```

写成类属性 + 在方法里 `self.edges.append(...)` ⇒ 全局污染。要么放 `__init__`，
要么明确它就该是类级别的（这时应该做成模块级变量或显式 `Registry.edges`）。

### 11.3 其它高频错误

| 症状 | 原因 |
|---|---|
| 放进 `set` 报 `unhashable type` | 定义了 `__eq__` 但没定义 `__hash__` |
| 子类改了可变父类状态，父类实例也变了 | 忘写 `super().__init__()` |
| `copy.copy` 后改副本，原件也变 | 浅拷贝：嵌套 list/dict 仍是同一对象，需要 `copy.deepcopy` |
| `isinstance(x, list)` 通过但 `isinstance(x, Sequence)` 更该用 | 面向接口而非具体类型 |
| 改了对象后它在 dict 里找不到了 | 对象被当键之后又改了参与 `__hash__` 的字段 |

---

## 12. 类型注解（写给静态检查器，也写给三个月后的自己）

```python
from __future__ import annotations      # 让注解变成字符串，前向引用不用加引号
from typing import Self                 # 3.11+

class Builder:
    def add(self, x: int) -> Self:      # 返回"自己的类型"，链式调用对子类也成立
        return self
```

- 现代写法：`list[int]`、`dict[str, int]`、`int | None`（3.10+），不要再用 `typing.List` / `Optional`。
- 泛型：`TypeVar` + `Generic[T]`，或者 3.12 的 `class Stack[T]:` 新语法。
- 注解**不产生运行时开销**（除非用 `typing.get_type_hints`），也**不做运行时校验**。
  要在运行时校验就上 `pydantic` 之类，或者手写 `if not isinstance(...): raise TypeError`。

---

## 13. 落到本项目：`graph.py` 该怎么分层

既定前提（见 `TO-DO.md` / 项目约定）：Python **只做外围**，算法本体不进 `graph.py`。

建议的三层，每层职责单一、彼此只通过数据交换：

1. **数据/协议层**：边表、点集的容器与 IO。
   - 用 `@dataclass`（或 `NamedTuple`）表达一条边；用"顶点数 + 边列表"表达一张图。
   - 输入解析（读 OJ 的 stdin 格式 / 读自己造的数据文件）单独成函数，**别塞进类**。
2. **算法适配层**：调用 C++ 侧可执行文件（`subprocess` + 文本协议，见
   `proj/tools/matching_verify/` 的既有先例），或调用暴力 Python 参考实现做对拍。
   - 这里适合**函数**而不是类：无状态、纯输入输出。
   - 需要配置参数时才引入"带参数的算法对象"（`__call__` 或 `run()`），不要为了对称硬套类。
3. **可视化/表现层**：需要**有状态**的对象（画布、节点视图、力导向参数、交互模式）。
   - 这才是 OOP 真正划算的地方：`Canvas` 持有渲染上下文，`NodeView` 持有坐标+标签，
     布局器用 `Protocol` 统一（`Force` / `Grid` / `Sugiyama` 互换）。
   - 交互模式（Draw / Edit / Delete）天然适合做成"策略对象"：
     一个 `Mode` 协议 + 若干实现，主循环只调 `mode.on_click(pos)`，避免一大串 `if mode == ...`。
   - 细节见 `图论可视化实现指南.md` 里对 CS Academy 五模式的实测归纳。

自查问题（写完一部分就过一遍）：

- [ ] 这个类有 **超过一个** 改变状态的理由吗？有 ⇒ 拆。
- [ ] 这个"类"其实只有一个方法、没有状态吗？是 ⇒ 改函数。
- [ ] 所有实例属性都在 `__init__` 里赋初值了吗？
- [ ] `__repr__` 写了吗？（调试时省一半时间）
- [ ] 可变的默认参数、可变的类属性，清干净了吗？
- [ ] 派生属性有没有缓存失效路径？没有缓存就别加缓存。
- [ ] 类型注解能过 Pylance 的 `basic` 模式吗？

---

## 14. 参考

- 官方教程 9. Classes：<https://docs.python.org/3/tutorial/classes.html>（权威、不过时）
- 官方 HOWTO：`dataclasses` / `abc` / `typing` 三篇（比二手教程可靠）
- `functools.total_ordering`、`functools.cached_property` 的文档说明（含边界条件）
- 本项目：`Code Style Standard.md`（C++ 侧规范，命名对照着看会发现两边习惯不同）、
  `图论可视化实现指南.md`（表现层选型）、`TO-DO.md`（状态口径）
