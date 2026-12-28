# Компилятор языка Funny

Компилятор императивного верифицируемого языка Funny на C++20 с трансляцией в промежуточное представление (IR), оптимизацией и генерацией байт-кода JVM (.class).

## Сборка

В корне проекта: ```make```.
Требуется g++ с поддержкой C++20 (проверено на MinGW g++ 15.2). cppasm уже собран и лежит в external/cppasm/ (include/cppasm и lib/libcppasm.a).

## Запуск

```
./compiler.exe <filename.fun> [флаги]
```
Флаги: ```-log``` (дампы AST.json, AAST.json, IR.txt в log/), ```-warn``` (предупреждения), ```-opt``` (оптимизации IR), ```-short``` (остановиться на первой фатальной ошибке; по умолчанию ошибки копятся), ```-path=<dir>``` (каталог для .class; по умолчанию — рядом с исходником).

Пример: ```./compiler.exe tests/my_program.fun -opt -log```
Создаёт tests/my_program.class (и epiResult.class для multi-return), дампы — в log/.

Для удобной работы рекомендуется добавить compiler.exe в PATH.

## Запуск сгенерированного кода

Сгенерированный класс — public final, функции — public static методы. Точки входа main нет (модуль импортируется). Для массивов нужен рантайм ImmutableIntArray (runtime/funny-runtime.jar).

```
javac -cp "tests;runtime\funny-runtime.jar" tests/Driver.java
java  -cp "tests;runtime\funny-runtime.jar" Driver
```

## Тесты

```make test``` — tests/test.cpp прогоняет tests/cases.json (200 кейсов: 1–188 — язык, 189–198 — многомерные массивы, 199–200 — объявления bool). Тесты запускаются в режиме ```-short```.

## Реализованные этапы

1. Лексический анализатор
2. Синтаксический анализатор
3. Семантический анализатор
4. Промежуточное представление (IR)
5. Оптимизатор
6. Генерация байт-кода JVM
7. Диагностика

## 1. Лексический анализатор

Преобразует исходный текст в поток токенов (std::vector<lexer::Token>) с координатами (line, column).

Реализация: ДКА с таблицей переходов (transition) и хэш-таблицей ключевых слов/разделителей (tokensMap).

Лексемы: ключевые слова (function, formula, requires, returns, ensures, uses, if, else, while, invariant, assert, assume, forall, exists, int, bool, true, false, and, or, not); идентификаторы; числа; операторы (+ - * / = == != < <= > >= -> =>); разделители; пропуск пробелов и комментариев // ...

Ошибки: SyntaxError: ... at line:col (цветные, копятся в diag::Diagnostics, при -short — первая же бросается).

## 2. Синтаксический анализатор (Parser)

Строит AST (ModuleNode) рекурсивным спуском; узлы выделяются в арене ASTContext; сериализация в JSON (dump()).

Верхний уровень (TopLevelNodes): FunctionNode (параметры, requires, returns, ensures, uses, тело), FormulaNode.

Операторы (StatementNodes): присваивание, обновление элемента массива (a[i] = v;), кортежное присваивание (a, b = f();), if-else, while с инвариантом, блоки, assert, assume.

Выражения/предикаты (ExprNodes, BoolExprNodes): приоритеты (not > and > or > правоассоциативная ->), вызовы, индексация (в т.ч. многомерная a[i][j]), ссылки на формулы, кванторы forall/exists.

Типы (TypeNodes): int, bool, int[], int[][], … (мерность хранится в TypeNode::dims).

## 3. Семантический анализатор и построение AAST

Проверяет статическую корректность и аннотирует AST (AAST).

Области видимости и символы: двухпроходная проверка модуля (регистрация функций/формул, затем тел); уникальность имён; области видимости requires/ensures/invariant/тела/кванторов.

Система типов: вывод типов неаннотированных локальных (uses) по первому присваиванию; проверка типов в арифметике, сравнениях, вызовах (включая мерность dims), индексации; length принимает массив любой мерности.

Неизменяемость и инициализация: запрет изменения параметров; анализ if-else для обязательной инициализации возвратов.

AAST: единая localTable со сквозными slotIndex; разметка узлов типами/слотами; флаги isArrayCopy/isArrayUpdate.

## 4. Промежуточное представление (IR)

Трёхадресный код (IR_translator.h/.cpp): Operand — int (≥0 — слот, <0 — константа -v-1); инструкции Assign, ArrayGet, ArraySet, Length, ArrayCopy, Call, GoTo, IfValue, IfCmp, Return; блоки CFG (Block), функции (Function с paramTypes/paramDims, slotTypes/slotDims, returnTypes/returnDims). Трансляция: translateModule → Function/Block; if/while → блоки с переходами; multi-return → CallInstruction с несколькими targets.

## 5. Оптимизатор

optimizer.cpp: simplifyConstants (свёртка констант, алгебраические упрощения), localCSE (CSE в пределах блока), localDCE (удаление неиспользуемых временных, def >= countLocalVars), greedyColoring (жадная раскраска графа конфликтов по живости — оценка числа «регистров»). Включается -opt.

## 6. Генерация байт-кода JVM

codegen/jvm.cpp через cppasm (ClassWriter с ComputeFrames, ClassBuilder/CodeBuilder):

один public final класс на модуль; функции → public static методы; int → I, bool → I (0/1), int[] → LImmutableIntArray;, int[][]/… → [×(dims−1) + LImmutableIntArray;; a[i] → ImmutableIntArray.get; a[i]=v → with (для 1D) / clone+aastore (для многомерных, value-семантика); length(a) → length() (1D) / arraylength (многомерные); b=a → ссылка/clone; multi-return: POJO <func>Result с public final полями v0..vN (для разнотипных возвратов; ТЗ-бонус), распаковка через getfield; инициализация локальных/возвратных массивов в прологе (пустой ImmutableIntArray / пустой массив ссылок).

## 7. Диагностика

diag::Diagnostics — общий сборщик сообщений (лексер, парсер, семантика). По умолчанию ошибки копятся и печатаются в конце (main возвращает 1); -short — первая фатальная ошибка бросает runtime_error. Формат: SyntaxError: ... at line:col, AccessNotArrayError: line:col. ... (цвет: красный — ошибки, жёлтый — предупреждения).

## Ограничения

bool поддержан частично: тип bool (I, 0/1), bool[] (ImmutableIntArray 0/1), объявления параметров/возвратов bool. Литералы true/false и сравнения/логика как выражения (b = x > 0), а также if (boolVar) — не поддержаны (парсер ожидает сравнение). Многомерные массивы — любая мерность в типах/дескрипторах и доступе; для dims ≥ 2 используется JVM-массив ссылок ImmutableIntArray[] с копированием при записи (value-семантика).