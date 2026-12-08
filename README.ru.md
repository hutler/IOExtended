![Инженерки Signal Hall у пульта управления](docs/media/signal-engineers.png)

# IOExtended

Плагин для связей между акторами прямо в редакторе уровня. В Signal Hall одна строка выключателя гасит двадцать ламп, а вторая через 0,6 секунды запускает реле и открывает дверь.

**Unreal Engine 5.8.4 · Windows x64 · v0.4.0 · MIT**

[Скачать готовый плагин](https://github.com/hutler/IOExtended/releases/download/v0.4.0/IOExtended-0.4.0-UE5.8.4-Win64.zip) · [Документация](docs/README.md) · [English](README.md)

![Выключатель гасит янтарные лампы. Синяя остаётся гореть, затем открывается дверь.](docs/media/signal-hall-relay.gif)

## Установка и первый запуск

1. Закройте редактор. Распакуйте архив в папку `Plugins` рядом с `.uproject`. Проверьте путь `ВашПроект/Plugins/IOExtended/IOExtended.uplugin`.
2. В UE 5.8.4 добавьте в Blueprint **IOExtended Component** или поставьте на уровень **I/O Relay**. Выберите актор и откройте **Window → IOExtended**.
3. Чтобы посмотреть готовую сцену, откройте `IOExtendedDemo.uproject` из репозитория и запустите **SignalHall** в PIE. **E** гасит свет и запускает реле, **R** возвращает свет и закрывает дверь. **F5 / F9** сохраняют и загружают состояние на хосте. [Отдельная Windows-демонстрация исходной сцены](https://github.com/hutler/IOExtended/releases/download/v0.2.0/SignalHall-0.2.0-Win64.zip)

## Логика уровня

В **I/O Variables** заведите `Fuses` типа Integer, `Required` типа Integer со значением 3 и `PowerOn` типа Bool. Предохранитель посылает `Add.Fuses(1)`, выключатель посылает `Toggle.PowerOn`. Оба выхода `Changed` запускают **I/O Compare** с условием `Fuses >= Required`. Его выход `True` запускает **I/O Boolean Gate**, который проверяет питание. Подключите выход `True` к `SetOpen(true)` двери. Откройте готовую карту `/Game/Maps/FuseBox` в демопроекте. Три нажатия **E** вставляют предохранители. **R** подаёт питание и открывает дверь, повторное **R** отключает питание и закрывает дверь. Значения реплицируются с сервера. Для каждой сохраняемой переменной включите **Save**. [Пошаговая схема и порты 16 акторов](docs/logic.md)

![FuseBox в PIE. Три нажатия E по очереди устанавливают предохранители. При счёте 3/3 дверь остаётся закрытой, пока R не включает питание. Затем дверь поднимается.](docs/media/fuse-box.gif)

## Отладка в PIE

Откройте **Window → IOExtended Trace**. Нажмите **E → R** быстрее чем за 0,6 секунды. Свет вернётся, дверь закроется и затем откроется по отложенному сигналу первого нажатия. Выберите последнюю доставку и проследите цепочку до выключателя. Во вкладке также видны переход клиентского запроса на сервер, сохранение ожидающей команды и доставка после загрузки ячейки. [Скриншоты из PIE и воспроизведение](docs/trace.md)

## Руководства

- **Первый уровень с нуля** · Установка, выключатель, лампы, задержка и проверка результата. [Подробный практикум на русском (PDF)](docs/IOExtended-Getting-Started-RU.pdf)
- **Сеть, SaveGame и World Partition** · [Руководство на русском](docs/runtime.md) · [Иллюстрированный PDF](docs/IOExtended-Guide-RU.pdf)
- **Логика и Trace** · [Новый практикум на английском (PDF)](docs/IOExtended-Logic-and-Trace-EN.pdf) · [Все материалы](docs/README.md)
- **Дистрибутивы** · [Релиз, исходники и контрольные суммы](https://github.com/hutler/IOExtended/releases/tag/v0.4.0)

IOExtended разработан самостоятельно под лицензией MIT. На подход к связям повлияли ActorIO и работа Джо Уинтергрина. Unreal Engine предоставляется Epic Games по отдельной лицензии. [ActorIO](https://github.com/HorizonGamesRoland/ActorIO) · [Статья Джо Уинтергрина](https://www.joewintergreen.com/i-o-systems-for-level-scripting/) · [Лицензия](LICENSE)
