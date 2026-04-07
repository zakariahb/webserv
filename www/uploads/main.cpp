/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: zalaksya <zalaksya@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/11/25 11:47:54 by zalaksya          #+#    #+#             */
/*   Updated: 2025/12/18 09:09:18 by zalaksya         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "easyfind.hpp"
#include "vector"
int main()
{
    std::vector<int> vec;

    vec.push_back(0);
    vec.push_back(1);
    vec.push_back(2);
    vec.push_back(3);
    vec.push_back(4);
    std::cout << "-----------------true-------------------\n";
    easyfind(vec, 4);
    std::cout << "-----------------false------------------\n";
    easyfind(vec, 9);
    return (0);
}
