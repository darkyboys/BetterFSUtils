# MakeFile of the project
CC = g++
FLAGS = -Wall -O2 -static -std=c++17

.PHONY: all clean install

all: read create_file delete write append create_folder list copy move search find stat tree

read: read.cc sandbox.hh
	${CC} -o read read.cc ${FLAGS}

create_file: create_file.cc sandbox.hh
	${CC} -o create_file create_file.cc ${FLAGS}

create_folder: create_folder.cc sandbox.hh
	${CC} -o create_folder create_folder.cc ${FLAGS}

delete: delete.cc sandbox.hh
	${CC} -o delete delete.cc ${FLAGS}

write: write.cc sandbox.hh
	${CC} -o write write.cc ${FLAGS}

append: append.cc sandbox.hh
	${CC} -o append append.cc ${FLAGS}

list: list.cc sandbox.hh
	${CC} -o list list.cc ${FLAGS}

copy: copy.cc sandbox.hh
	${CC} -o copy copy.cc ${FLAGS}

move: move.cc sandbox.hh
	${CC} -o move move.cc ${FLAGS}

search: search.cc sandbox.hh
	${CC} -o search search.cc ${FLAGS}

find: find.cc sandbox.hh
	${CC} -o find find.cc ${FLAGS}

stat: stat.cc sandbox.hh
	${CC} -o stat stat.cc ${FLAGS}

tree: tree.cc sandbox.hh
	${CC} -o tree tree.cc ${FLAGS}

clean:
	rm -rf read create_file delete write append create_folder list copy move search find stat tree

install:
	mv read create_file delete write append create_folder list copy move search find stat tree ~/.local/share/openutilsmcp/utils