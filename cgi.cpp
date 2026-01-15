/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cgi.cpp                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: zalaksya <zalaksya@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/06 11:49:34 by zalaksya          #+#    #+#             */
/*   Updated: 2026/01/15 11:10:30 by zalaksya         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "server_linux.hpp"

void ft_delete()
{
    // check the permision 
	// if file exist 
	// delete using std::remouve
	std::string  path = "/mnt/homes/zalaksya/webserv";
	struct stat info;
	if (stat(path.c_str(), &info) != 0)
	{
		
		std::cout << "resourse not found" << std::endl;
		return ;
	}
	// if (info.st_mode)
	// if ()
	// std::
	                                
}


dfgh
sdfghj