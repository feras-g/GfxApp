#pragma once

#include <functional>
#include <queue>

struct ResouceDeletionQueue
{
	std::queue<std::function<void()>> deletion_queue;

	/* Pushes a deletion function call with its arguments to the queue */
	void push(std::function<void()> destroy_function_call)
	{
		deletion_queue.push(destroy_function_call);
	}

	/* Call destroy functions in submission order (FIFO) */
	void execute()
	{
		while (!deletion_queue.empty())
		{
			deletion_queue.front()();
			deletion_queue.pop();
		}
	}
};