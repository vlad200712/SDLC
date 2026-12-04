# ADR Templates / Шаблоны ADR

Architecture Decision Record (ADR) — запись значимого архитектурного или проектного решения с обоснованием.

> **Разработан на кафедре ЭВМ, БГУИР в учебных целях.**

## 📑 Что такое MADR?

**MADR** (Markdown Architectural Decision Records) — легковесный Markdown-шаблон для документирования решений. Решения, которые **имеют значение** (matter).

> *«An Architectural Decision (AD) is a justified software design choice that addresses a functional or non-functional requirement of architectural significance.»*

## 📑 Выбор шаблона

| Шаблон | Когда использовать |
|--------|-------------------|
| `adr-template.md` | Полный шаблон с подсказками |
| `adr-template-en.md` | Полный шаблон с подсказками на английском языке |

## 📂 Именование файлов

Формат: `NNNN-title-with-dashes.md`

- `NNNN` — порядковый номер (0001–9999)
- `title-with-dashes` — суть решения в нижнем регистре через дефис

Примеры:
- `0001-use-postgresql-as-primary-db.md`
- `0002-choose-react-for-frontend.md`
- `0003-adopt-microservices-architecture.md`

## 📂 Структура каталога решений

```
docs/decisions/
├── 0001-use-postgresql-as-primary-db.md
├── 0002-choose-react-for-frontend.md
└── 0003-adopt-microservices-architecture.md
```

Для крупных проектов возможна категоризация:

```
docs/decisions/
├── backend/
│   └── 0001-use-quarkus.md
└── frontend/
    └── 0001-use-vuejs.md
```

## 🎯 Обязательные разделы ADR

1. **Context and Problem Statement** — контекст и постановка проблемы
2. **Considered Options** — рассмотренные альтернативы
3. **Decision Outcome** — выбранное решение с кратким обоснованием

## 🎯 Опциональные разделы

- **Decision Drivers** — драйверы решения
- **Consequences** — последствия (Good / Bad / Neutral)
- **Confirmation** — как будет проверяться соблюдение решения
- **Pros and Cons of the Options** — детальный разбор альтернатив
- **More Information** — ссылки, бенчмарки, связанные ADR

## 🔄 Жизненный цикл ADR

Статусы решения (в метаданных):
- `proposed` — предложено, обсуждается
- `accepted` — принято
- `rejected` — отклонено
- `deprecated` — устарело
- `superseded by ADR-NNNN` — заменено другим решением

## 🔗 Связь с SRS и SDD

В рамках данного процесса каждый ADR должен указывать:
- Какие требования SRS он адресует (через ID `REQ-XXX`)
- Какие элементы дизайна SDD затронуты (через ID в разделе 3 SDD)

## 📋 Реестр принятых решений проекта AutoService

| ID | Заголовок | Дата | Связанные элементы SDD |
|---|---|---|---|
| [ADR-0001](0001-use-postgresql-and-sqlite-hybrid-storage.md) | Использование гибридного хранения PostgreSQL и SQLite | 2026-11-19 | `DV-002`, `DV-003`, `DV-009`, `DV-012` |
| [ADR-0002](0002-use-jwt-with-rbac-for-authentication.md) | Применение JWT и серверного RBAC для аутентификации и авторизации | 2026-11-19 | `DV-002`, `DV-003`, `DV-004`, `DV-010`, `DV-012` |
| [ADR-0003](0003-use-qt-quick-mvvm-and-shared-domain-library.md) | Паттерн MVVM в клиенте Qt Quick и выделение общей доменной библиотеки `AutoServiceCore` | 2026-11-20 | `DV-002`, `DV-005`, `DV-007`, `DV-010`, `DV-012` |
| [ADR-0004](0004-pessimistic-locking-for-slot-booking.md) | Пессимистическая блокировка и ограничение PostgreSQL против двойного бронирования | 2026-11-20 | `DV-003`, `DV-005`, `DV-006`, `DV-008`, `DV-010`, `DV-011`, `DV-012` |
| [ADR-0005](0005-resilient-external-api-adapters.md) | Изолированные адаптеры внешних сервисов с таймаутами, повторами и fallback | 2026-11-20 | `DV-002`, `DV-004`, `DV-005`, `DV-009`, `DV-010`, `DV-011`, `DV-012` |
| [ADR-0006](0006-photo-evidence-storage-and-team-scaling.md) | Хранение фотоотчётов доп. работ и декомпозиция под подключение Junior-разработчика | 2026-11-20 | `DV-002`, `DV-003`, `DV-005`, `DV-009`, `DV-010`, `DV-011`, `DV-012` |
| [ADR-0007](0007-uml-behavioral-modeling-and-traceability.md) | Сквозное динамическое моделирование поведения на языке UML в формате `draw.io XML` | 2026-12-01 | `DV-005`, `DV-006`, `DV-010`, `DV-011`, `DV-012` |
| [ADR-0008](0008-uml-static-structure-modeling.md) | Статическое структурное моделирование UML 2.5 и прямая трассируемость в архитектуру C++17 | 2026-12-04 | `DV-002`, `DV-009`, `DV-012` |
