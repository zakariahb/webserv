NAME = webserv

SRC = main.cpp 


FLAGS = -Wall -Wextra -Werror -std=c++98

OB = $(SRC:.cpp=.o)

all : $(NAME)

$(NAME) : $(OB)
	c++ $(FLAGS) -o  $(NAME) $(OB)

%.o : %.cpp 
	c++ $(FLAGS) -c $< -o $@

clean :
	rm -rf $(OB)

fclean : clean
	rm -rf $(NAME)

re : fclean all 