# I/O Branch

## English

Store one boolean condition and select a route when tested.

### Setup

Set the initial Condition in Details. A new Branch starts false.

### Inputs

Set(Bool) stores a value. Toggle flips it. Test checks the current state. SetAndTest(Bool) stores and immediately checks the supplied value.

### Outputs

Test and SetAndTest emit exactly one of True and False. Set and Toggle update state without firing either output.

### Example

Send Set(true) when the key is found. Wire the door button to Test, True → Door.Open and False → a locked-door sound input.

## Русский

Запоминает одно логическое условие и выбирает маршрут по запросу.

### Настройка

Задайте начальное Condition в Details. Новый Branch начинает со значения false.

### Входы

Set(Bool) записывает, Toggle инвертирует, Test проверяет текущее состояние. SetAndTest(Bool) записывает значение и сразу проверяет его.

### Выходы

На Test и SetAndTest срабатывает ровно один выход True или False. Set и Toggle только меняют состояние.

### Пример

При подборе ключа отправьте Set(true). Подключите кнопку двери к Test, True → Door.Open, а False — ко входу звука закрытой двери.
