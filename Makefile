NAME = main

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98

SRCS = server_linux.cpp main.cpp config/ConfigParser.cpp config/Location.cpp config/ServerConfig.cpp config/Token.cpp
OBJS = $(SRCS:.cpp=.o)
DEPS = server_linux.hpp config/ConfigParser.hpp config/Location.hpp config/ServerConfig.hpp config/Token.hpp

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