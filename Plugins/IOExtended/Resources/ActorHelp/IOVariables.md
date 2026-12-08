# I/O Variables

## English

Store named Bool, Integer, Float and Name values and expose typed ports for each definition.

### Setup

In Definitions choose a unique name, initial type and value. Enable Save per value when it should survive a slot reload. Blueprint can read the current value with Get Variable.

### Inputs

Set.name(value) replaces any matching type. Add.name(value) adds Integer or Float of the same type. Toggle.name flips a Bool. Integer addition clamps at the 32-bit limits.

### Outputs

Changed.name emits after an actual change. The output is a signal. To pass the new value, select Variable as the outgoing row’s value source. A delayed row keeps the value sampled when it fired.

### Example

Define Fuses as Integer, initially 0. Each socket sends Add.Fuses(1). Connect Changed.Fuses → Compare.Test and compare Fuses against 3.

### Operation examples

Set.PowerOn(true) stores a Bool.

Add.Fuses(1) changes 2 to 3 (Integer).

Toggle.PowerOn changes true to false.

Changed.Fuses signals the write. Get Variable(Fuses) reads 3.

## Русский

Хранит именованные значения Bool, Integer, Float и Name и создаёт для них типизированные порты.

### Настройка

В Definitions задайте уникальное имя, тип и начальное значение. Включите Save у переменных, которые нужно восстанавливать из слота. Для чтения в Blueprint есть Get Variable.

### Входы

Set.имя(значение) записывает значение того же типа. Add.имя(значение) прибавляет Integer или Float того же типа. Toggle.имя инвертирует Bool. Сумма Integer ограничена диапазоном int32.

### Выходы

Changed.имя сообщает о фактическом изменении. Чтобы передать само значение, выберите Variable как источник параметра исходящей связи. Связь с задержкой сохраняет значение на момент отправки.

### Пример

Создайте Fuses типа Integer со значением 0. Каждый разъём вызывает Add.Fuses(1). Свяжите Changed.Fuses → Compare.Test и сравните Fuses с 3.

### Примеры операций

Set.PowerOn(true) записывает Bool.

Add.Fuses(1) меняет 2 на 3 (Integer).

Toggle.PowerOn меняет true на false.

Changed.Fuses сообщает об изменении. Get Variable(Fuses) читает 3.
