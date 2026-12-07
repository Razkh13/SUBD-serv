CXX = g++
CXXFLAGS = -std=c++17 -O0 -pthread -I. -ICLI -IhashMap -IJSON -IServer -IserverWork -IThreads -IThreads/queueTasks

COMMON_SRCS = Server/UNIONserv.cpp Server/server.cpp \
              JSON/ServerPartJSON.cpp JSON/JSON.cpp JSON/JSONParser.cpp JSON/Operators.cpp \
              hashMap/serverHashM.cpp hashMap/HashMap.cpp \
              Threads/threadManager.cpp Threads/threadsWork.cpp Threads/queueTasks/queue.cpp

all: db_server db_client

db_server: serverWork/server_main.cpp $(COMMON_SRCS)
	$(CXX) $(CXXFLAGS) serverWork/server_main.cpp $(COMMON_SRCS) -o db_server

db_client: serverWork/client_main.cpp Server/client.cpp $(COMMON_SRCS)
	$(CXX) $(CXXFLAGS) serverWork/client_main.cpp Server/client.cpp $(COMMON_SRCS) -o db_client

clean:
	rm -f db_server db_client
