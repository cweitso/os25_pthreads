#include <pthread.h>
#include <unistd.h>
#include <vector>
#include <iostream>
#include "consumer.hpp"
#include "ts_queue.hpp"
#include "item.hpp"
#include "transformer.hpp"

#ifndef CONSUMER_CONTROLLER
#define CONSUMER_CONTROLLER

class ConsumerController : public Thread {
public:
	// constructor
	ConsumerController(
		TSQueue<Item*>* worker_queue,
		TSQueue<Item*>* writer_queue,
		Transformer* transformer,
		int check_period,
		int low_threshold,
		int high_threshold
	);

	// destructor
	~ConsumerController();

	virtual void start();

	void cleanup();

private:
	std::vector<Consumer*> consumers;

	TSQueue<Item*>* worker_queue;
	TSQueue<Item*>* writer_queue;

	Transformer* transformer;

	// Check to scale down or scale up every check period in microseconds.
	int check_period;
	// When the number of items in the worker queue is lower than low_threshold,
	// the number of consumers scaled down by 1.
	int low_threshold;
	// When the number of items in the worker queue is higher than high_threshold,
	// the number of consumers scaled up by 1.
	int high_threshold;

	static void* process(void* arg);
};

// Implementation start

ConsumerController::ConsumerController(
	TSQueue<Item*>* worker_queue,
	TSQueue<Item*>* writer_queue,
	Transformer* transformer,
	int check_period,
	int low_threshold,
	int high_threshold
) : worker_queue(worker_queue),
	writer_queue(writer_queue),
	transformer(transformer),
	check_period(check_period),
	low_threshold(low_threshold),
	high_threshold(high_threshold) {
}

ConsumerController::~ConsumerController() {}

void ConsumerController::start() {
	// TODO: starts a ConsumerController thread
	pthread_create(&t, nullptr, ConsumerController::process, (void*)this);
}

void ConsumerController::cleanup() {
	for (Consumer* consumer : this->consumers) {
		// enqueue sentinel in cancel
		consumer->cancel();
	}
	for (Consumer* consumer : this->consumers) {
		consumer->join();
		delete consumer;
	}
	consumers.clear();
}

void* ConsumerController::process(void* arg) {
	// TODO: implements the ConsumerController's wrk
	ConsumerController* controller = (ConsumerController*)arg;
	
	while (true) {
		// Get current worker queue size
		int queue_size = controller->worker_queue->get_size();
		int num_consumers = controller->consumers.size();
		
		// Check if we should scale up
		if (queue_size > controller->high_threshold) {
			Consumer* new_consumer = new Consumer(
				controller->worker_queue,
				controller->writer_queue,
				controller->transformer
			);
			new_consumer->start();
			controller->consumers.push_back(new_consumer);
			std::cout << "Scaling up consumers from " << num_consumers 
			          << " to " << (num_consumers + 1) << std::endl;
		}
		// Check if we should scale down (only decrease if more than 1 consumers)
		else if (queue_size < controller->low_threshold && num_consumers > 1) {
			Consumer* consumer_to_remove = controller->consumers.back();
			consumer_to_remove->cancel();
			consumer_to_remove->join();
			controller->consumers.pop_back();
			std::cout << "Scaling down consumers from " << num_consumers 
			          << " to " << (num_consumers - 1) << std::endl;
		}
		
		// Sleep for check_period microseconds
		usleep(controller->check_period);
	}
	
	return nullptr;
}

#endif // CONSUMER_CONTROLLER_HPP
