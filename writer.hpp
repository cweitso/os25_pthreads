#include <fstream>
#include "thread.hpp"
#include "ts_queue.hpp"
#include "item.hpp"

#ifndef WRITER_HPP
#define WRITER_HPP

class Writer : public Thread {
public:
	// constructor
	Writer(int expected_lines, std::string output_file, TSQueue<Item*>* output_queue);

	// destructor
	~Writer();

	virtual void start() override;
private:
	// the expected lines to write,
	// the writer thread finished after output expected lines of item
	int expected_lines;

	std::ofstream ofs;
	TSQueue<Item*> *output_queue;

	// the method for pthread to create a writer thread
	static void* process(void* arg);
};

// Implementation start

Writer::Writer(int expected_lines, std::string output_file, TSQueue<Item*>* output_queue)
	: expected_lines(expected_lines), output_queue(output_queue) {
	ofs = std::ofstream(output_file);
}

Writer::~Writer() {
	ofs.close();
}

void Writer::start() {
	// TODO: starts a Writer thread
	pthread_create(&t, nullptr, Writer::process, (void*)this);
}

void* Writer::process(void* arg) {
	// TODO: implements the Writer's work
	Writer* writer = (Writer*)arg;
	
	printf("Writer: Starting to write %d items\n", writer->expected_lines);
	
	int count = 0;
	while (writer->expected_lines--) {
		// Take an item from output queue
		Item* item = writer->output_queue->dequeue();
		
		if (writer->ofs.is_open()) {
			// Write item to file
			writer->ofs << *item;
			writer->ofs.flush(); // Ensure data is written immediately
			count++;
			
			if (count % 50 == 0) {
				printf("Writer: Written %d items (key=%d, val=%llu, opcode=%c)\n", 
				       count, item->key, item->val, item->opcode);
			}
		} else {
			fprintf(stderr, "Writer: Error - output file is not open!\n");
		}
		
		// Clean up the item
		delete item;
	}
	
	printf("Writer: Finished writing %d items\n", count);
		
	return nullptr;
}

#endif // WRITER_HPP
