CXX = g++
CXXFLAGS = -std=c++17 -O2 -pthread -I. -ICLI -IhashMap -IJSON -IServer -IserverWork -IThreads -IThreads/queueTasks
SRCS = serverWork/server_main.cpp \
       Server/UNIONserv.cpp Server/server.cpp \
       JSON/ServerPartJSON.cpp JSON/JSON.cpp JSON/JSONParser.cpp JSON/Operators.cpp \
       hashMap/serverHashM.cpp hashMap/HashMap.cpp \
       Threads/threadManager.cpp Threads/threadsWork.cpp Threads/queueTasks/queue.cpp

db_server: $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o db_server
