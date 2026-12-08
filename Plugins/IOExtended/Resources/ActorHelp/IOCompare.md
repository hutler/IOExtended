# I/O Compare

## English

Compare two operands when Test arrives. Read each operand from a literal or a variable container.

### Setup

Set Left, Right and Operation. Integer and Float may be mixed. Bool and Name require the same type on both sides.

### Inputs

Test reads both current values. Equal and NotEqual test equality and inequality. Less, LessOrEqual, Greater and GreaterOrEqual test <, ≤, > and ≥. Only numeric operands support ordering. Numeric equality is exact.

### Outputs

True or False indicates the result. An unavailable variable or incompatible operands produce a Skipped reason in Trace and neither output fires.

### Example

Set Left to the Fuses variable, Right to integer 3 and Operation to GreaterOrEqual. Wire Changed.Fuses → Test and True → Door.Open.

### Operation examples

Equal — 3 == 3 → True.

NotEqual — Red != Blue → True (Name).

Less — 2 < 2 → False.

LessOrEqual — 2 ≤ 2 → True.

Greater — 3 > 2 → True.

GreaterOrEqual — 3 ≥ 4 → False.

## Русский

Сравнивает два операнда в момент прихода Test. Каждый операнд берётся из литерала или контейнера переменных.

### Настройка

Задайте Left, Right и Operation. Integer и Float можно смешивать. Для Bool и Name оба операнда должны иметь одинаковый тип.

### Входы

Test читает оба текущих значения. Equal — равно, NotEqual — не равно. Less, LessOrEqual, Greater и GreaterOrEqual означают <, ≤, > и ≥. Порядок проверяется только у чисел. Равенство чисел точное.

### Выходы

True или False передаёт результат. Если переменная недоступна или типы несовместимы, в Trace появится причина Skipped. Выход не сработает.

### Пример

Поставьте слева переменную Fuses, справа целое 3, выберите GreaterOrEqual. Соедините Changed.Fuses → Test и True → Door.Open.

### Примеры операций

Equal — 3 == 3 → True.

NotEqual — Red != Blue → True (Name).

Less — 2 < 2 → False.

LessOrEqual — 2 ≤ 2 → True.

Greater — 3 > 2 → True.

GreaterOrEqual — 3 ≥ 4 → False.
