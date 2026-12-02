# import importlib.resources as resources
import argparse
from pathlib import Path
from mcotp import McotpScanner
from database import Database


parser = argparse.ArgumentParser(
    description="Creates an SQLite music database by a MCOTP-compliant directory tree"
)

parser.add_argument("root", type=Path, help="Root of a MCOTP-compliant directory tree")
parser.add_argument("dbfile", type=Path, help="Name of the database file to be created")

args = parser.parse_args()
root = args.root
db_file: Path = args.dbfile

if db_file.exists() and not db_file.is_file:
    print(f"Cannot use {db_file} as a database because it is not a file!")
    exit(-1)

# We always create the database from scratch
db_file.unlink(missing_ok=True)

database = Database(db_file)
with Database(db_file) as database:
    scanner = McotpScanner(database, root)
    scanner.scan()
