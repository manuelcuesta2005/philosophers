/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor_philo.c                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mcuesta- <marvin@42.fr>                    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2025/04/12 14:19:14 by mcuesta-          #+#    #+#             */
/*   Updated: 2025/04/12 14:19:16 by mcuesta-         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */
#include "../philo.h"

bool can_eat(size_t i, t_program *program)
{
	size_t left;
	size_t right;
	bool result;

	left = (i + program->total_philos - 1) % program->total_philos;
	right = (i + 1) % program->total_philos;
	pthread_mutex_lock(&program->monitor_lock);
	result = (program->state[i] == HUNGRY && program->state[left] != EATING && program->state[right] != EATING);
	pthread_mutex_unlock(&program->monitor_lock);
	return (result);
}

void take_forks(size_t i, t_program *program, t_philo *philo)
{
	pthread_mutex_lock(&program->monitor_lock);
	program->state[i] = HUNGRY;
	pthread_mutex_unlock(&program->monitor_lock);
	while (!is_dead(program))
	{
		if (can_eat(i, program) == true)
		{
			pthread_mutex_lock(philo->left_fork);
			philo->has_left_fork = 1;
			print_status(philo, "has taken the left fork", MAGENTA);
			if (program->total_philos == 1)
			{
				ft_usleep(philo->time_die);
				pthread_mutex_unlock(philo->left_fork);
				philo->has_left_fork = 0;
				return;
			}
			pthread_mutex_lock(philo->right_fork);
			philo->has_right_fork = 1;
			print_status(philo, "has taken the right fork", MAGENTA);
			pthread_mutex_lock(&program->monitor_lock);
			program->state[i] = EATING;
			pthread_mutex_unlock(&program->monitor_lock);
			break;
		}
	}
}

void put_forks(size_t i, t_program *program, t_philo *philo)
{
	pthread_mutex_lock(&program->monitor_lock);
	if (program->state[i] == EATING)
	{
		program->state[i] = THINKING;
		pthread_mutex_unlock(&program->monitor_lock);
		if (philo->has_right_fork)
		{
			pthread_mutex_unlock(philo->right_fork);
			philo->has_right_fork = 0;
		}
		if (philo->has_left_fork)
		{
			pthread_mutex_unlock(philo->left_fork);
			philo->has_left_fork = 0;
		}
		return;
	}
	pthread_mutex_unlock(&program->monitor_lock);
}

void test_meals(t_program *program)
{
	size_t i;

	if (program->meals_required > 0)
	{
		pthread_mutex_lock(&program->meal_lock);
		i = 0;
		while (i < (size_t)program->total_philos)
		{
			if (program->philos[i].meals_eaten < program->meals_required)
				break;
			i++;
		}
		if (i == (size_t)program->total_philos)
		{
			pthread_mutex_unlock(&program->meal_lock);
			pthread_mutex_lock(&program->dead_lock);
			program->dead = 1;
			pthread_mutex_unlock(&program->dead_lock);
			return;
		}
		pthread_mutex_unlock(&program->meal_lock);
	}
}

void *monitor(void *arg)
{
	size_t i;
	size_t last_eaten;
	t_program *program;

	program = (t_program *)arg;
	while (!is_dead(program))
	{
		test_meals(program);
		i = 0;
		while (i < (size_t)program->total_philos)
		{
			pthread_mutex_lock(&program->philos[i].last_eaten_time_lock);
			last_eaten = program->philos[i].last_eaten_time;
			pthread_mutex_unlock(&program->philos[i].last_eaten_time_lock);
			pthread_mutex_lock(&program->monitor_lock);
			if ((get_current_time() - last_eaten) >= program->philos[i].time_die)
			{
				print_status(&program->philos[i], "died", RED);
				pthread_mutex_lock(&program->dead_lock);
				program->dead = 1;
				pthread_mutex_unlock(&program->dead_lock);
				pthread_mutex_unlock(&program->monitor_lock);
				return (NULL);
			}
			pthread_mutex_unlock(&program->monitor_lock);
			i++;
		}
	}
	return (NULL);
}
