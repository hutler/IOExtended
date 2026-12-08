# I/O Spawner

## English

Create an instance of an actor class at the spawner’s transform.

### Setup

Set Actor Class and position and rotate the spawner. Unreal applies the class’s normal spawn and collision rules.

### Inputs

Spawn requests one new actor. Each input call attempts another spawn.

### Outputs

Spawned signals success, Failed signals failure. Read Last Spawned in Blueprint to obtain the most recent result. A failed attempt clears that reference.

### Example

Assign a pickup Blueprint. Connect Timer.Tick → Spawn. Use Spawned to flash an indicator and Failed to report a blocked spawn point.

## Русский

Создаёт экземпляр класса с трансформом спавнера.

### Настройка

Выберите Actor Class, поставьте и поверните спавнер. Unreal применяет обычные правила создания и коллизии выбранного класса.

### Входы

Spawn запрашивает создание одного экземпляра. Каждый новый вызов делает отдельную попытку.

### Выходы

Spawned сообщает об успехе, Failed — о неудаче. В Blueprint читайте Last Spawned, чтобы получить созданный экземпляр. После неудачной попытки ссылка сбрасывается.

### Пример

Назначьте Blueprint предмета. Соедините Timer.Tick → Spawn. По Spawned включите индикатор, по Failed сообщите о занятой точке появления.
