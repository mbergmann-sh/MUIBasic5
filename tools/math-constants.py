#!/usr/bin/env python3
"""Prints the constants of core/src/mb5_math.c, from 60 digits."""
from decimal import Decimal as D, getcontext

getcontext().prec = 70


def atan(x):                            # |x| <= 1/2
    total, power, n = D(0), x, 1
    while abs(power) > D(10) ** -66:
        total += power / n * (1 if n % 4 == 1 else -1)
        power *= x * x
        n += 2
    return total


def log(x):
    s = (x - 1) / (x + 1)
    total, power, n = D(0), s, 1
    while abs(power) > D(10) ** -66:
        total += power / n
        power *= s * s
        n += 2
    return 2 * total


def cut(x, bits):
    """x rounded to a number with so many bits."""
    scale = 0
    while abs(x) * D(2) ** scale < D(2) ** (bits - 1):
        scale += 1
    while abs(x) * D(2) ** scale >= D(2) ** bits:
        scale -= 1
    return (x * D(2) ** scale).to_integral_value() / D(2) ** scale


def show(name, x, *bits):
    parts = []
    for b in bits:
        parts.append(cut(x, b))
        x -= parts[-1]
    print(name + ' ' + ', '.join(float(p).hex() + ' ' + repr(float(p))
                                 for p in parts))


PI = 16 * atan(D(1) / 5) - 4 * atan(D(1) / 239)
LN2 = log(D(2))
show('pi/2', PI / 2, 25, 25, 25, 53)
show('pi/2', PI / 2, 53, 53)
show('ln2', LN2, 32, 53)
show('ln2', LN2, 53, 53)
for i in range(1, 9):
    c = D(i) / 8
    a = atan(c) if i <= 4 else 2 * atan(c / (1 + (1 + c * c).sqrt()))
    show('atan(%d/8)' % i, a, 53, 53)
