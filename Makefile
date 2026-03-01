NAME = webserv

CXX = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98 #-fsanitize=address -g

SRCS = parsing_main.cpp parse/Request.cpp parse/Response.cpp
OBJS = $(SRCS:.cpp=.o)
DEPS = parse/Request.hpp parse/Response.hpp parse/Enums.hpp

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

## TEST NGINX SERVER ON PORT 8001

srv:
	make -C nginx_test

srv-exec:
	docker exec -it nginx_webserv sh

srv-down:
	make down -C nginx_test

srv-clean:
	make clean -C nginx_test

srv-fclean: srv-clean
	make fclean -C nginx_test

srv-re: srv-fclean srv
