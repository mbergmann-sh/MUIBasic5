' ACE: SUBs that give a value and call themselves, local variables
DECLARE SUB LONGINT fact(LONGINT n)
LONGINT big
big = fact(10)
PRINT big; fact(5) + 1
PRINT double$("ab"); LEN(double$("abc"))
x% = 4
PRINT half(x%); x%
CALL counter
CALL counter
counter
PRINT gcd%(48, 18)

SUB LONGINT fact(LONGINT n)
  IF n < 2 THEN
    fact = 1
  ELSE
    fact = n * fact(n - 1)
  END IF
END SUB

SUB double$(a$)
  double$ = a$ + a$
END SUB

SUB SINGLE half(SHORTINT v)
  v = v + 1
  half = v / 2
END SUB

SUB counter
  n = n + 1
  PRINT n;
END SUB

SUB SHORTINT gcd(SHORTINT a, SHORTINT b)
  IF b = 0 THEN
    gcd = a
  ELSE
    gcd = gcd(b, a MOD b)
  END IF
END SUB
CONST tenth! = 0.5, word$ = "text"
DIM nums%(2)
nums%(1) = 7
total% = 1
SUB sum
  SHARED nums%, total%
  total% = total% + nums%(1) * tenth! * 2
END SUB
sum
PRINT total%; tenth!; word$; LEN(word$)
