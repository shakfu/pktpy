# api.Database and api.DBResult

SQLite databases, through Max's database API. `Database` methods work on the main thread only, except `is_open()` and `pointer()`. Arguments are positional only.

## api.Database

`api.Database()` is closed until `open()`.

| Method | Result |
|-|-|
| `open(name, filepath=None)` | opens or creates a database. Without `filepath` it is in memory only |
| `close()` | closes it; does nothing if already closed |
| `is_open()` | `True` or `False` |
| `query(sql, params=None)` | runs SQL; returns a `DBResult`. Each `?` takes the next value of `params`, a list or tuple |
| `create_table(tablename)` | creates a table with one column, the primary key `<tablename>_id` |
| `add_column(tablename, columnname, columntype, flags=None)` | adds a column. `flags` is extra SQL, e.g. `"DEFAULT 0"` |
| `get_last_insert_id()` | primary key of the last inserted row |
| `transaction_start()`, `transaction_end()` | begin and commit a transaction. They nest: call `transaction_end()` once per start |
| `transaction_flush()` | commits and closes all open transactions |
| `pointer()` | address of the Max object; 0 if closed |

- A failed call raises `RuntimeError`, without SQLite's message.
- Objects opened with the same name share one database. Its contents are lost when the last one closes, unless it has a file.
- `create_table` does nothing if the table exists. `add_column` raises if the column exists.
- Group many inserts into a file database in one transaction. Otherwise each one is written to disk separately.
- Pass values in `params`: quotes in them then cannot break or change the SQL. They can be `None`, `bool`, `int`, `float`, `str` or `bytes`. Do not put quotes around the `?`.
- A `?` stands for a value only, not a table or column name. The number of `?` and values must match, or `query` raises `ValueError`.

## api.DBResult

Returned by `query()`. Record and field indexes start at 0. A result stays valid after the database closes.

| Method | Result |
|-|-|
| `len(r)`, `numrecords()` | number of records |
| `numfields()` | number of fields |
| `fieldname(field)` | field name |
| `get_string(record, field)` | the value as a `str` |
| `get_long(record, field)` | the value as an `int` |
| `get_float(record, field)` | the value as a `float`, in single precision |
| `get_record(record)` | one record, as a list of strings |
| `to_list()` | all records, as a list of lists of strings |
| `clear()` | empties the result |
| `reset()` | resets Max's own record iterator; the methods above do not use it |

- An index out of range gives `None`, or 0 from `get_long`.
- SQL `NULL` reads as `"0"`. To tell them apart, use `COALESCE(column, 'none')` in the query.
- For full precision use `float(r.get_string(record, field))`.

## Example

```python
db = api.Database()
db.open("sessions")                 # in memory; add a full path to keep it
db.create_table("notes")
db.add_column("notes", "title", "TEXT")
db.add_column("notes", "level", "REAL")

db.transaction_start()
for title, level in [("it's one", 0.5), ("two", 0.25)]:
    db.query("INSERT INTO notes (title, level) VALUES (?, ?)", [title, level])
db.transaction_end()

r = db.query("SELECT title, level FROM notes ORDER BY level")
names = [r.fieldname(i) for i in range(r.numfields())]
rows = [dict(list(zip(names, row))) for row in r.to_list()]
api.post(str(rows))                 # values are strings
db.close()
```

For key-value data, `api.Dictionary` is simpler.
