// Проверка, что массив b является развёрнутой копией массива a
formula isReversed(a: int[], b: int[]) =>
    length(a) == length(b) and
    forall(i: int | not (0 <= i and i < length(a)) or b[i] == a[length(a) - 1 - i])

// Разворот массива и подсчёт суммы элементов
function reverseAndSum(src: int[])
    requires length(src) >= 0
    returns dst: int[], total: int
    ensures isReversed(src, dst)
    uses i, n
{
    n = length(src);
    i = 0;
    total = 0;
    // dst на входе в функцию уже пустой массив []

    while (i < n)
        invariant 0 <= i and i <= n
              and length(dst) == i
              and forall(k: int | not (0 <= k and k < i) or dst[k] == src[n - 1 - k])
    {
        // Запись по индексу i расширяет массив dst на 1 элемент
        dst[i] = src[n - 1 - i];
        total = total + src[i];
        i = i + 1;
    }
}

// Демонстрация вызова функции с множественным возвратом,
// копирования массивов и автоматического заполнения промежутков нулями
function buildAndTest()
    returns res: int[], sum: int
    ensures length(res) == 4 and res[0] == 30 and res[1] == 0 and res[2] == 20 and res[3] == 10 and sum == 60
    uses tmp, copy
{
    // Формируем массив с пропуском: [10, 20, 0, 30]
    tmp[0] = 10;
    tmp[1] = 20;
    tmp[3] = 30; // индекс 2 автоматически заполняется нулём

    // Семантика копирования: copy получает независимую копию tmp
    copy = tmp;
    copy[0] = 999; // изменение copy не влияет на tmp

    // Кортежное присваивание из вызова функции
    res, sum = reverseAndSum(tmp);

    assert tmp[0] == 10;
    assert copy[0] == 999;
}
