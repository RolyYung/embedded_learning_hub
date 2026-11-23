// case 后面可以是const 修饰的变量吗?
// 严格意义上 是不允许的. 这解释了const 为什么叫readonly更准确, 而不是常量. 因为常量可以被case语句引用.
#include <stdio.h>

int main()
{
  const int a = 0;
  int b = 0;
  switch (b)
  {
  case a:
    printf("value a \n");
    break;

  default:
    break;
  }
  return 0;
}