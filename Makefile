NAME = webserv

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 #-fsanitize=address -g

SRCS = main.cpp utils.cpp config/ConfigParser.cpp config/Location.cpp config/ServerConfig.cpp server/ServerManager.cpp server/Client.cpp parse/Request.cpp parse/ClientContext.cpp parse/SessionManager.cpp parse/Response.cpp
OBJS = $(SRCS:.cpp=.o)
DEPS = webserv.hpp config/ConfigParser.hpp config/Location.hpp config/ServerConfig.hpp config/Token.hpp server/ServerManager.hpp server/Client.hpp parse/Request.hpp parse/Response.hpp parse/ClientContext.hpp parse/SessionManager.hpp parse/Enums.hpp

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

%.o: %.cpp $(DEPS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
