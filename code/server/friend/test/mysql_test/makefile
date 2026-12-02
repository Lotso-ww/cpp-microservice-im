CFLAGS = -I/usr/include/mysql -I../../../odb/ -I../../../common -I./
SRCS = main.cc \
       friend_apply-odb.cxx \
       relation-odb.cxx \
       chat_session-odb.cxx \
       chat_session_member-odb.cxx
main : $(SRCS)
	g++ -std=c++17 $^ -o $@  -lodb-mysql $(CFLAGS) -lodb -lodb-boost -lfmt -lspdlog -lgflags

.PHONY : clean
clean:
	rm -rf main