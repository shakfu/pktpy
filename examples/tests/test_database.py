"""
Test api.Database and api.DBResult on in-memory databases
"""

import api


def new_db(name):
    """A database with table notes(id, title, value) and two rows"""
    db = api.Database()
    db.open(name)
    db.create_table("notes")
    db.add_column("notes", "title", "VARCHAR(50)")
    db.add_column("notes", "value", "REAL")
    db.query("INSERT INTO notes (title, value) VALUES ('one', 1.5)")
    db.query("INSERT INTO notes (title, value) VALUES ('two', 2)")
    return db


def test_database_closed():
    db = api.Database()
    assert not db.is_open() and db.pointer() == 0
    assert raises(RuntimeError, db.query, "SELECT 1")
    assert raises(RuntimeError, db.transaction_start)
    db.close()


def test_database_open_and_close():
    db = api.Database()
    db.open("apitest_db1")
    assert db.is_open() and db.pointer() != 0
    db.close()
    assert not db.is_open()


def test_database_select():
    db = new_db("apitest_db2")
    r = db.query("SELECT title, value FROM notes ORDER BY title")
    assert len(r) == r.numrecords() == 2 and r.numfields() == 2
    assert r.fieldname(0) == "title" and r.fieldname(1) == "value"
    assert r.get_string(0, 0) == "one"
    assert r.get_float(0, 1) == 1.5
    assert r.get_long(1, 1) == 2
    db.close()


def test_database_records():
    db = new_db("apitest_db3")
    r = db.query("SELECT title FROM notes ORDER BY title")
    assert r.get_record(1) == ["two"]
    assert r.to_list() == [["one"], ["two"]]
    db.close()


def test_database_empty_result():
    db = new_db("apitest_db4")
    r = db.query("SELECT title FROM notes WHERE title = 'none'")
    assert len(r) == 0 and r.to_list() == []
    db.close()


def test_database_last_insert_id():
    db = new_db("apitest_db5")
    assert db.get_last_insert_id() == 2
    db.close()


def test_database_transaction():
    db = new_db("apitest_db6")
    db.transaction_start()
    db.query("INSERT INTO notes (title) VALUES ('three')")
    db.transaction_end()
    assert db.query("SELECT COUNT(*) FROM notes").get_long(0, 0) == 3
    db.close()


def test_database_bad_sql():
    db = new_db("apitest_db7")
    assert raises(RuntimeError, db.query, "SELECT FROM WHERE")
    assert len(db.query("SELECT title FROM notes")) == 2
    db.close()


def test_database_result_null():
    r = api.DBResult()
    assert len(r) == 0 and r.to_list() == []
    assert raises(RuntimeError, r.get_string, 0, 0)


def test_database_result_clear():
    db = new_db("apitest_db8")
    r = db.query("SELECT title FROM notes")
    r.reset()
    r.clear()
    assert len(r) == 0
    db.transaction_flush()
    db.close()
