# I/O Timer

## English

Emit a signal after an interval, once or repeatedly.

### Setup

Set Interval in seconds and Repeat. Defaults are 1 second and repetition enabled. The minimum effective interval is 0.001 seconds.

### Inputs

Start arms an idle timer. An active timer keeps its deadline on Start. Restart starts a full interval from now. Stop cancels future ticks.

### Outputs

Tick fires after each completed interval. With Repeat disabled, the timer stops after the first Tick.

### Example

Set Interval to 2 and turn Repeat off. Connect Switch.OnPressed → Restart and Tick → Lamp.TurnOff. A second press restarts the two-second countdown.

## Русский

Выдаёт сигнал по истечении интервала один раз или периодически.

### Настройка

Задайте Interval в секундах и Repeat. По умолчанию интервал равен 1 секунде, повтор включён. Минимальный интервал — 0,001 секунды.

### Входы

Start запускает свободный таймер. Повторный Start сохраняет срок уже идущего отсчёта. Restart начинает полный интервал заново. Stop отменяет будущие срабатывания.

### Выходы

Tick приходит по завершении интервала. При выключенном Repeat таймер после первого Tick останавливается.

### Пример

Установите Interval = 2 и выключите Repeat. Свяжите Switch.OnPressed → Restart и Tick → Lamp.TurnOff. Повторное нажатие заново запускает двухсекундный отсчёт.
