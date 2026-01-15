
srv:
	make -C nginx_test

down:
	make down -C nginx_test

clean:
	make clean -C nginx_test

fclean: srv-clean
	make fclean -C nginx_test
