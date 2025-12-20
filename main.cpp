#include <assert.h>
#include <stdlib.h>
#include "ts_queue.hpp"
#include "item.hpp"
#include "reader.hpp"
#include "writer.hpp"
#include "producer.hpp"
#include "consumer_controller.hpp"

#define READER_QUEUE_SIZE 200
#define WORKER_QUEUE_SIZE 200
#define WRITER_QUEUE_SIZE 4000
#define CONSUMER_CONTROLLER_LOW_THRESHOLD_PERCENTAGE 20
#define CONSUMER_CONTROLLER_HIGH_THRESHOLD_PERCENTAGE 80
#define CONSUMER_CONTROLLER_CHECK_PERIOD 1000000

int main(int argc, char** argv) {
	assert(argc == 4);

	int n = atoi(argv[1]);
	std::string input_file_name(argv[2]);
	std::string output_file_name(argv[3]);

	// TODO: implements main function
	Transformer* transformer = new Transformer();
	
	// Create three queues
	TSQueue<Item*>* input_queue = new TSQueue<Item*>(READER_QUEUE_SIZE);
	TSQueue<Item*>* worker_queue = new TSQueue<Item*>(WORKER_QUEUE_SIZE);
	TSQueue<Item*>* output_queue = new TSQueue<Item*>(WRITER_QUEUE_SIZE);
	
	// Create and start Reader thread
	Reader* reader = new Reader(n, input_file_name, input_queue);
	reader->start();
	
	// Create and start 4 Producer threads
	Producer* producers[4];
	for (int i = 0; i < 4; i++) {
		producers[i] = new Producer(input_queue, worker_queue, transformer);
		producers[i]->start();
	}
	
	// Create and start ConsumerController thread
	int low_threshold = WORKER_QUEUE_SIZE * CONSUMER_CONTROLLER_LOW_THRESHOLD_PERCENTAGE / 100;
	int high_threshold = WORKER_QUEUE_SIZE * CONSUMER_CONTROLLER_HIGH_THRESHOLD_PERCENTAGE / 100;
	ConsumerController* consumer_controller = new ConsumerController(
		worker_queue,
		output_queue,
		transformer,
		CONSUMER_CONTROLLER_CHECK_PERIOD,
		low_threshold,
		high_threshold
	);
	consumer_controller->start();
	
	// Create and start Writer thread
	Writer* writer = new Writer(n, output_file_name, output_queue);
	writer->start();
	
	// Wait for reader to finish
	reader->join();
	
	// Wait for writer to finish, then all task are finished
	writer->join();
	printf("writer in main done\n");

	// Cancel consumer controller and clean up consumers
	
	consumer_controller->cancel();
	consumer_controller->join();
	consumer_controller->cleanup();
	printf("consumer controller in main done\n");
	// Clean up threads first (but don't delete queues yet - threads might still be cleaning up)
	input_queue->enqueue(nullptr);
	for (int i = 0; i < 4; i++) {
		producers[i]->cancel();
		producers[i]->join();
		delete producers[i];
	}
	printf("producer in main done\n");
	delete reader;
	delete writer;
	delete consumer_controller;
	
	// Now safe to delete queues and transformer
	delete input_queue;
	delete worker_queue;
	delete output_queue;
	delete transformer;

	return 0;
}
