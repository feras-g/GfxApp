#ifndef GFXAPP_CORE_INCLUDE_UTILS_RESOURCEDELETIONQUEUE_HPP
#define GFXAPP_CORE_INCLUDE_UTILS_RESOURCEDELETIONQUEUE_HPP

#include <functional>
#include <queue>

struct ResouceDeletionQueue
{
	std::queue<std::function<void()>> deletionQueue;

	/* Pushes a deletion function call to the queue */
	void push(std::function<void()> destroyFunctionCall)
	{
		deletionQueue.push(destroyFunctionCall);
	}

	/* Call destroy functions in submission order (FIFO) */
	void execute()
	{
		while (!deletionQueue.empty())
		{
			deletionQueue.front()();
			deletionQueue.pop();
		}
	}
};

#endif  // GFXAPP_CORE_INCLUDE_UTILS_RESOURCEDELETIONQUEUE_HPP
