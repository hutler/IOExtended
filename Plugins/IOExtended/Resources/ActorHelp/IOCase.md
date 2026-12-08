# I/O Case

## English

Route an incoming Name to the output with the matching case.

### Setup

Add unique names to Cases. The component builds a Case.name output for each nonempty entry.

### Inputs

Select(Name) takes the name from the connection’s literal or a Name variable.

### Outputs

Case.name fires on a match. Default handles unknown names and None.

### Example

Add Red and Blue. Send Select with Blue, then connect Case.Blue → BlueLamp.TurnOn. Send Green to test Default.

## Русский

Направляет значение Name в соответствующий выход.

### Настройка

Добавьте уникальные имена в Cases. Для каждого непустого имени компонент создаст выход Case.имя.

### Входы

Select(Name) принимает имя из параметра связи или переменной типа Name.

### Выходы

При совпадении срабатывает Case.имя. Для неизвестного имени или None срабатывает Default.

### Пример

Добавьте Red и Blue. Передайте Blue во вход Select и свяжите Case.Blue → BlueLamp.TurnOn. Передайте Green, чтобы проверить Default.
