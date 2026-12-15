# containerOutOfBoundsIndexExpression

**Message**: Out of bounds access of v, index 'v.size()' is out of bounds.<br/>
**Category**: Undefined Behaviour<br/>
**Severity**: Error<br/>
**Language**: C++

## Description

An index expression itself (for example `v[v.size()]`) provably reaches or exceeds the container's own
size.

## Motivation

Accessing a container out of bounds is undefined behaviour. This particular shape is easy to write by
accident - `v.size()` looks like it should be the last valid position, but it is actually one past it.

There is no warning for `s[s.size()]` when `s` is a `std::string`, because that is a valid access of the
terminating null character.

## How to fix

Before:
```cpp
#include <vector>
void f(std::vector<int> v) {
    v[v.size()] = 1; // <- containerOutOfBoundsIndexExpression: one past the last element
}
```

After:
```cpp
#include <vector>
void f(std::vector<int> v) {
    v[v.size() - 1] = 1;
}
```

## Related checkers

- [containerOutOfBounds.md](containerOutOfBounds.md) - the more general out-of-bounds container access
  check that this is a special case of.
