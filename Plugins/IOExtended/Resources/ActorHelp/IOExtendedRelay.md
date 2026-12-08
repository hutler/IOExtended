# I/O Relay

## English

Forward a signal while a route is enabled. Use a relay when several senders should share one set of outgoing connections.

### Setup

Enabled starts on. Put any delay on the outgoing connection row.

### Inputs

Trigger calls the relay. Enable opens it, Disable closes it and Toggle flips its state.

### Outputs

Then fires once for a permitted Trigger. A disabled relay receives Trigger silently. A Blueprint subclass can override Trigger.

### Example

Switch.OnPressed → Relay.Trigger. Connect Relay.Then → Door.Open with a 0.5 s delay. Disable the relay and test the switch again.

## Русский

Пропускает сигнал, пока маршрут включён. Через одно реле несколько источников могут управлять общей цепочкой.

### Настройка

Изначально Enabled включён. Задержку задавайте в исходящей связи реле.

### Входы

Trigger запускает реле. Enable разрешает передачу, Disable запрещает, Toggle переключает состояние.

### Выходы

Then срабатывает на каждый разрешённый Trigger. У выключенного реле Trigger завершается без Then. В Blueprint-наследнике можно переопределить Trigger.

### Пример

Switch.OnPressed → Relay.Trigger. Свяжите Relay.Then → Door.Open с задержкой 0,5 с. Выключите реле и снова проверьте выключатель.
