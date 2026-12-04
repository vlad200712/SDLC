---
status: "accepted"
date: 2026-12-04
decision-makers: Кожемякин В. О. (Архитектор ПО)
consulted: Преподаватель Внук О. М.
informed: Команда разработки (Senior + Junior)
---

# ADR-0008: Статическое структурное моделирование UML 2.5 и прямая трассируемость в архитектуру C++17

## Контекст и постановка задачи

По итогам лабораторной работы № 5 в проекте **AutoService** были унифицированы поведенческие модели (`DV-005` диаграмма последовательности, `DV-006` диаграмма состояний, `DV-010` диаграмма вариантов использования, `DV-011` диаграмма активности) в формате `draw.io XML` (`ADR-0007`) и создан начальный каркас C++17. Для завершения архитектурного проектирования в рамках лабораторной работы № 6 необходимо:

1. Зафиксировать полную статическую структуру системы на языке **UML 2.5**:
   - **диаграмму классов** (`uml/class.drawio`, `DV-012`): абстрактная иерархия сущностей (`Entity` → `User`, `Vehicle`, `Order`), пять интерфейсов сервисного/инфраструктурного слоя, отношения композиции (`◆—`) и агрегации (`◇—`), статические финальные утилиты (`{final}`), а также прикладные сервисы и ViewModel;
   - **структурированную диаграмму компонентов** (`uml/component.drawio`, `DV-002`): три подсистемы `«subsystem»` (`AutoServiceClient`, `AutoServiceServer`, `AutoServiceCore`) с граничными портами, делегирующими соединителями (`delegation connectors`) к внутренним компонентам-экземплярам (`:Part`) и сборками интерфейсов «шар-гнездо» (`ball-and-socket`);
   - **диаграмму развёртывания и манифестации** (`uml/deployment.drawio`, `DV-009`): трёхмерные узлы устройств (`«device»`) и сред выполнения (`«executionEnvironment»`), контейнеры Docker, артефакты сборки (`.exe`, `.a`, `.db`, `.yml`, `.sql`) и отношения `«manifest»` к компонентам.
2. Обеспечить **однозначное соответствие 1-к-1** между статическими UML-диаграммами, документацией `SDD v1.2`, системой сборки `CMake` и реализацией на `C++17` с модульным/интеграционным тестированием в `CTest`.

Какой формат, технологический процесс и правила синхронизации выбрать для моделирования статической структуры и её связи с кодовой базой C++17?

## Драйверы решения

* **Единообразие с ЛР5 и требования ГОСТ/UML 2.5:** чёрно-белая монохромная графика (`#ffffff` / `#000000`), шрифт `GOSTRUS type B` (курсив), строгий синтаксис UML 2.5 без цветных стикеров или расхождений с методическими эталонами кафедры ЭВМ.
* **Прямая трассируемость в C++17 и CMake (`REQ-BUILD-001`, `REQ-MAINT-001`, `REQ-REUSE-001`):** каждый блок на диаграмме классов и компонентов должен соответствовать реальным заголовочным файлам, классам, методам и статическим библиотекам `AutoServiceCore`, `AutoServiceServer`, `AutoServiceClient`.
* **Воспроизводимость в Git и автоматизация экспорта:** текстовое хранение XML-исходников в репозитории (`uml/*.drawio`) с детерминированным экспортом в PDF/PNG через `draw.io.exe` и проверкой на ревью через `git diff`.
* **Синхронизация с поведенческой моделью ЛР5 (`ADR-0007`):** классы, интерфейсы и операции статической модели должны покрывать все объекты и сообщения, использованные в `UC-01`–`UC-11` (`DV-005`, `DV-006`, `DV-010`, `DV-011`).

## Рассмотренные варианты

* **Вариант 1:** `PlantUML` (текстовая генерация SVG/PNG из `.puml`)
* **Вариант 2:** `Graphviz DOT` (автоматическая генерация графов зависимостей)
* **Вариант 3:** `draw.io XML` со шрифтом `GOSTRUS type B` и автоматизированным CLI-экспортом (`draw.io.exe`)

## Итог решения

Выбран вариант: **«`draw.io XML` со шрифтом `GOSTRUS type B` и CLI-экспортом»**, потому что он обеспечивает полное визуальное соответствие нотации UML 2.5 (включая вложенные структурированные подсистемы с портами, разъёмы «шар-гнездо», трёхмерные кубы узлов развёртывания и `«manifest»`), сохраняет единый стандарт оформления с поведенческими диаграммами ЛР5 (`ADR-0007`) и позволяет хранить детерминированные XML-исходники под контролем версий Git.

### Последствия

* **Хорошо**, потому что все 7 UML-диаграмм проекта (`use-case`, `activity`, `state`, `sequence`, `class`, `component`, `deployment`) выполнены в едином стиле (`GOSTRUS type B`, чёрно-белая графика) и едином репозитории `uml/*.drawio`.
* **Хорошо**, потому что прямая синхронизация с `CMakeLists.txt` и заголовочными файлами `src/` исключает «мёртвую» документацию: любые расхождения в именах классов, интерфейсов или артефактов выявляются на этапе сборки и прогона `CTest`.
* **Нейтрально**, потому что при добавлении новых классов или CMake-целей в будущих итерациях необходимо обновлять как исходный код, так и соответствующие узлы в `uml/*.drawio` с переэкспортом PNG/PDF.
* **Плохо**, потому что точное позиционирование портов, ролей и кратностей в `draw.io XML` требует аккуратного контроля геометрии (визуальной проверки экспортированных PDF), в отличие от автокомпоновки Graphviz.

### Подтверждение

Соблюдение данного решения проверяется:
1. Наличием версионируемых XML-исходников `uml/class.drawio`, `uml/component.drawio`, `uml/deployment.drawio` (использующих `fontFamily=GOSTRUS type B`, `fontStyle=2`, монохромную палитру) и их растровых копий в `uml/images/` и `sdd/images/`.
2. Успешным экспортом в PDF/PNG через `draw.io.exe` без наложения надписей и обрезания границ.
3. Успешной сборкой целей `AutoServiceCore`, `AutoServiceServer`, `AutoServiceClient`, `AutoService`, `AutoServiceTests` через `CMake + Ninja + MinGW g++` и прохождением всех тестов `ctest --test-dir build --output-on-failure` с кодом возврата `0`.

## Плюсы и минусы вариантов

### Вариант 1: PlantUML (`.puml`)

Текстовое описание диаграмм с автоматической раскладкой через движок Graphviz/Smetana.

* **Хорошо**, потому что минимальная трудоёмкость создания простых диаграмм классов.
* **Плохо**, потому что сложно точно воспроизвести UML 2.5 структурированные подсистемы с граничными портами, делегирующими соединителями и вложенными артефактами в стиле ГОСТ без ручной правки координат.
* **Плохо**, потому что нарушает стилистическое единство с диаграммами ЛР5, переведёнными на `draw.io XML` (`ADR-0007`).

### Вариант 2: Graphviz DOT

Описание узлов и направленных рёбер на языке DOT.

* **Хорошо**, потому что удобен для анализа графа `#include`-зависимостей.
* **Плохо**, потому что не поддерживает нативную семантику UML 2.5 (композиция/агрегация, видимость `+`/`#`/`-`, порты компонентов, 3D-узлы развёртывания).

### Вариант 3: `draw.io XML` со шрифтом `GOSTRUS type B`

Открытый XML-формат с точным контролем UML-нотации и автоматическим CLI-рендерингом.

* **Хорошо**, потому что позволяет 100% точно отразить все конструкции UML 2.5 (интерфейсы, обобщение, композицию, агрегацию, порты, ball-and-socket, `«manifest»`).
* **Хорошо**, потому что хранится в текстовом XML-виде в Git и рендерится в векторный PDF и PNG высокого разрешения (`--scale 2`).
* **Плохо**, потому что требует дисциплины при поддержании актуальности координат и связей при рефакторинге кода.

## Механизмы построения статических моделей и прямого/обратного проектирования (Forward & Reverse Engineering)

В проекте **AutoService** статические диаграммы строятся по двунаправленному процессу **Forward & Reverse Engineering**:

1. **Прямое проектирование (`SDD/ADR → UML → C++17`):**
   - На основе ограничений из `ADR-0001`–`ADR-0006` и контрактов `DV-003`, `DV-004`, `DV-007` формируется доменная модель с выделением базового абстрактного класса `Entity` (чисто виртуальный `entityType() const = 0`) и производных сущностей `User`, `Vehicle`, `Order`.
   - Критические границы подсистем изолируются через абстрактные C++17-интерфейсы (`IOrderRepository`, `IMediaStorage`, `IPushGateway`, `IVinDecoderAdapter`, `IAuditLogger`), что реализует принцип инверсии зависимостей (DIP) и позволяет тестировать бизнес-логику с mock/in-memory реализациями без внешней БД PostgreSQL.
   - Утилиты предметной области оформляются как финальные классы со статическими методами (`VinValidator`, `PriceCalculator`, `OrderStateMachine`), что прямо переносится в класс-блоки со стереотипом `{final}` и подчёркнутыми статическими операциями в `uml/class.drawio`.
2. **Обратное проектирование и верификация (`C++17 / CMake → UML`):**
   - Каждый заголовочный файл из `src/core/`, `src/server/`, `src/client/` сверяется с `uml/class.drawio`: проверяются области видимости (`+` `public`, `#` `protected`, `-` `private`), производные запросы (`Order::activeServicesCount()`, `Order::isCancellable()`), кратности композиции (`Order ◆— 1..* ServiceItem`, `AdditionalWorkRequest ◆— 1..3 OrderPhoto`) и агрегации (`User ◇— 0..* Vehicle`, `Order ◇— 0..* AdditionalWorkRequest`).
   - Цели сборки из `CMakeLists.txt` (`AutoServiceCore` → `libAutoServiceCore.a`, `AutoServiceServer` → `libAutoServiceServer.a`, `AutoServiceClient` → `libAutoServiceClient.a`, исполняемый файл `AutoService.exe`) напрямую проецируются в три `«subsystem»`-подсистемы на `uml/component.drawio` и в артефакты/манифестации (`«manifest»`) внутри узлов `Клиентское устройство` и `Сервер СТО` на `uml/deployment.drawio`.

## Связи между статическими и поведенческими диаграммами и реализацией C++17

| Элемент поведенческой модели (ЛР5) | Статическая структура (ЛР6: Class / Component / Deployment) | Реализация C++17 и проверка (CTest) |
|---|---|---|
| `UC-01` (`DV-010`: регистрация, вход, блокировка, RBAC) | `User` (`Entity`), `TokenPair`, `AuthService`, `AuthRbacGuard` (`DV-012`); порт `IAuthApi` в `AutoServiceServer` (`DV-002`) | `src/core/Entity.h`, `src/core/DomainTypes.h`, `src/server/AuthAndOpsServices.h/.cpp`, `src/client/ViewModels.h/.cpp` |
| `UC-02`, `UC-03` (`DV-010`: гараж, VIN-декодирование) | `Vehicle` (`Entity`), `VinValidator` `{final}`, `IVinDecoderAdapter` ← `NhtsaVinAdapter`, `VehicleService`, `GarageViewModel` | `src/core/VinValidator.h/.cpp`, `src/server/Interfaces.h`, `src/server/RepositoriesAndAdapters.h/.cpp`, `src/server/AuthAndOpsServices.h/.cpp` |
| `UC-04`, `UC-05`, `UC-06` (`DV-005`, `DV-006`, `DV-011`: расчёт и бронирование слота) | `Order` (`Entity`), `ServiceItem` (`◆—`), `PriceCalculator` `{final}`, `OrderStateMachine` `{final}`, `IOrderRepository` ← `InMemoryOrderRepository`, `BookingService`, `BookingTx`, `BookingViewModel` | `src/core/PriceCalculator.*`, `src/core/OrderStateMachine.*`, `src/server/ApplicationServices.*`, `src/client/ViewModels.*` |
| `UC-07`, `UC-08` (`DV-006`, `DV-010`: смена статуса, доп. работы и фотоотчёт) | `AdditionalWorkRequest` (`◇—` к `Order`), `OrderPhoto` (`◆— 1..3`), `IMediaStorage` ← `LocalMediaStorage`, `IPushGateway` ← `FcmPushGateway`, `ExtraWorkService`, `PhotoUploadTask`, `StaffViewModel`, том `media_volume` (`DV-009`) | `src/core/DomainTypes.h/.cpp`, `src/server/Interfaces.h`, `src/server/RepositoriesAndAdapters.*`, `src/server/ApplicationServices.*`, `src/client/ViewModels.*` |
| `UC-09`, `UC-10` (`DV-010`: история, экспорт JSON, напоминания о ТО) | `MaintenanceReminder`, `ReminderScheduler`, `SqliteCacheRepository`, `JsonServiceBookExporter`, артефакт `sqlite_cache.db` (`DV-009`) | `src/client/SqliteCacheRepository.h/.cpp`, `src/client/JsonServiceBookExporter.h/.cpp`, `src/server/ApplicationServices.*`, `tests/test_autoservice.cpp` |
| Аудит и операционный мониторинг (`DV-005`, `DV-004`) | `AuditEntry`, `HealthStatus`, `IAuditLogger` ← `AuditLogger`, `HealthService`, контейнеры `nginx`, `autoservice-api`, `PostgreSQL 16`, `backup-cron` (`DV-009`) | `src/server/Interfaces.h`, `src/server/AuthAndOpsServices.*`, `src/main.cpp`, `tests/test_autoservice.cpp` (14 тестов `AutoServiceUnitTests`) |

## Дополнительная информация

* **Связанные требования SRS:** `REQ-BUILD-001`, `REQ-MAINT-001`, `REQ-REUSE-001`, `REQ-PORT-001`, `REQ-INST-001`, `REQ-FUNC-001`–`REQ-FUNC-032`, `REQ-SEC-001`–`REQ-SEC-010`, `REQ-INT-001`–`REQ-INT-009`.
* **Связанные элементы SDD:** `DV-002` (Компонентная архитектура `uml/component.drawio`), `DV-009` (Топология развёртывания и манифестации `uml/deployment.drawio`), `DV-012` (Логическое представление классов `uml/class.drawio`), а также поведенческие представления `DV-005`, `DV-006`, `DV-010`, `DV-011`.
* **Связанные ADR:** [`ADR-0001`](0001-use-postgresql-and-sqlite-hybrid-storage.md), [`ADR-0002`](0002-use-jwt-with-rbac-for-authentication.md), [`ADR-0003`](0003-use-qt-quick-mvvm-and-shared-domain-library.md), [`ADR-0004`](0004-pessimistic-locking-for-slot-booking.md), [`ADR-0005`](0005-resilient-external-api-adapters.md), [`ADR-0006`](0006-photo-evidence-storage-and-team-scaling.md), [`ADR-0007`](0007-uml-behavioral-modeling-and-traceability.md).
