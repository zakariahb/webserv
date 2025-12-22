NAME = main

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -fsanitize=address -g -std=c++98

SRCS = server_linux.cpp main.cpp
OBJS = $(SRCS:.cpp=.o)
DEPS = server_linux.hpp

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