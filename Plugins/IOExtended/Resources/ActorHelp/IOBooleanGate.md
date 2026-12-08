# I/O Boolean Gate

## English

Combine a list of boolean conditions each time Test arrives.

### Setup

In Conditions, add Bool literals or variable references. Select All or Any. Supply at least one condition.

### Inputs

Test reads every condition. All gives true when every operand is true. Any gives true when at least one is true. Every operand must be readable, even when an earlier value determines the result.

### Outputs

True or False carries the outcome. An empty list, unavailable variable or non-Bool operand produces a Trace reason and neither output fires.

### Example

Set All with PowerOn and KeyInserted. Send either variable’s Changed output to Test. Connect True → Door.Open and False → Door.Close.

### Operation examples

All(true, false) → False. All(true, true) → True.

Any(true, false) → True. Any(false, false) → False.

## Русский

Объединяет список логических условий каждый раз, когда приходит Test.

### Настройка

Добавьте в Conditions литералы Bool или ссылки на переменные. Выберите All или Any. Задайте хотя бы одно условие.

### Входы

Test читает все условия. All даёт true, если истинны все значения. Any даёт true, если истинно хотя бы одно. Каждый операнд должен быть доступен, даже если результат уже понятен по первому.

### Выходы

True или False передаёт результат. Пустой список, недоступная переменная или тип, отличный от Bool, дают причину в Trace без срабатывания выхода.

### Пример

Выберите All для PowerOn и KeyInserted. Подключите Changed обеих переменных к Test, затем True → Door.Open и False → Door.Close.

### Примеры операций

All(true, false) → False. All(true, true) → True.

Any(true, false) → True. Any(false, false) → False.
