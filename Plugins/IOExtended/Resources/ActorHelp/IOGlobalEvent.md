# I/O Global Event

## English

Broadcast a named event to loaded listeners in the same world.

### Setup

Give each participating Global Event the same nonempty Event Name. Each listener defines its own outgoing connections.

### Inputs

Broadcast publishes the Event Name configured on that instance. It takes no value.

### Outputs

OnEvent fires on each matching instance, including the broadcaster. A blank name produces no event. Unloaded listeners miss the broadcast.

### Example

Set two listeners to Alarm. Send Switch.OnPressed → first.Broadcast and connect the second listener’s OnEvent to Lamp.TurnOn.

## Русский

Рассылает именованное событие загруженным слушателям в том же мире.

### Настройка

Задайте участникам одинаковое непустое Event Name. Каждый слушатель настраивает собственные исходящие связи.

### Входы

Broadcast публикует Event Name данного экземпляра. Параметр не требуется.

### Выходы

OnEvent срабатывает у каждого подходящего экземпляра, включая отправителя. Пустое имя не даёт события. Выгруженный слушатель его пропустит.

### Пример

Назовите два события Alarm. Соедините Switch.OnPressed → первое.Broadcast и второе.OnEvent → Lamp.TurnOn.
