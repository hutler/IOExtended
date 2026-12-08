# I/O Counter

## English

Track a whole-number count and signal when it lands exactly on a target.

### Setup

Set initial Count and Target in Details. The defaults are 0 and 3. Reset always sets the count to zero.

### Inputs

Increment and Decrement change Count by one. Add(Integer) adds a signed amount. Set(Integer) assigns an exact count. Reset sets zero.

### Outputs

Changed fires after a change. ReachedTarget follows Changed if the new value equals Target. Jumping past the target or setting the same value does not trigger it.

### Example

Set Target to 3. Connect each socket to Increment, then ReachedTarget → Door.Open. Test moving from 2 to 4 with Add(2).

## Русский

Считает целые значения и сообщает, когда новое значение точно совпало с целью.

### Настройка

В Details задайте начальный Count и цель Target. По умолчанию это 0 и 3. Reset возвращает счётчик к нулю.

### Входы

Increment и Decrement меняют Count на единицу. Add(Integer) прибавляет число с учётом знака. Set(Integer) задаёт точное значение. Reset устанавливает 0.

### Выходы

Changed срабатывает при изменении. Затем ReachedTarget срабатывает при точном равенстве Target. Перескок через цель и повторная запись прежнего значения его не вызывают.

### Пример

Поставьте Target = 3. Подключите разъёмы к Increment, а ReachedTarget → Door.Open. Проверьте переход с 2 на 4 через Add(2).
