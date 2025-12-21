# Team Members & Contributions

 ### 1. **資工系碩一 114062545 左晁瑋**
 ### 2. **資工系碩一 114062594 吳嘉榮**

| 工作項目 | 分工 |
| -------- | -------- |
| 功能實作 | 吳嘉榮 |
| 文件撰寫 | 左晁瑋 & 吳嘉榮 |
| 功能測試 & Debug | 左晁瑋 & 吳嘉榮 |
| 實驗 | 左晁瑋 |

# Implementation
### `ts_queue.hpp`
這個資料結構需要提供enqueue/dequeue適當的blocking，存取時也要確保mutually exclusive
- enqueue實作
    - 用mutex確保任意呼叫是mutual exclusive
    - 用conditional variable: cond_enqueue，在滿queue的狀況下sleep
    - 
- dequeue實作
    - 同樣用mutex確保呼叫是mutual exclusive
    - 用conditional variable: cond_dequeue，在空queue的狀況下sleep
- get_size()
    - 回傳queue的大小，同樣用mutex確保mutual exclusive

```c
template <class T>
TSQueue<T>::TSQueue(int buffer_size) : buffer_size(buffer_size) {
	// TODO: implements TSQueue constructor
	buffer = new T[buffer_size];
	size = 0;
	head = 0;
	tail = 0;
	pthread_mutex_init(&mutex, nullptr);
	pthread_cond_init(&cond_enqueue, nullptr);
	pthread_cond_init(&cond_dequeue, nullptr);
}

template <class T>
TSQueue<T>::~TSQueue() {
	// TODO: implenents TSQueue destructor
	delete[] buffer;
	pthread_mutex_destroy(&mutex);
	pthread_cond_destroy(&cond_enqueue);
	pthread_cond_destroy(&cond_dequeue);
}

template <class T>
void TSQueue<T>::enqueue(T item) {
	// TODO: enqueues an element to the end of the queue
	pthread_mutex_lock(&mutex);
	
	while (size == buffer_size) {
		pthread_cond_wait(&cond_enqueue, &mutex);
	}

	buffer[tail] = item;
	tail = (tail + 1) % buffer_size;
	size++;

	pthread_cond_signal(&cond_dequeue);
	pthread_mutex_unlock(&mutex);
}

template <class T>
T TSQueue<T>::dequeue() {
	// TODO: dequeues the first element of the queue
	pthread_mutex_lock(&mutex);
	

	while (size == 0) {
		pthread_cond_wait(&cond_dequeue, &mutex);
	}

	T item = buffer[head];
	head = (head + 1) % buffer_size;
	size--;
	
	pthread_cond_signal(&cond_enqueue);
	pthread_mutex_unlock(&mutex);

	return item;
}

template <class T>
int TSQueue<T>::get_size() {
	// TODO: returns the size of the queue
	pthread_mutex_lock(&mutex);
	int current_size = size;
	pthread_mutex_unlock(&mutex);
	return current_size;
}

#endif // TS_QUEUE_HPP
```

### `consumer.hpp`
- start(): create pthread，作為consumer的
- cancel(): enqueue一個結束訊號，consumer dequeue的時候就可以自己停止
- process():
    - 在while loop迴圈中，dequeue worker queue
    - 用pthread_setcanceltype等函式來確保不會在處理到一半被cancel
    - 結束條件: 當全部工作完成，會在worker queue中放進nullptr。如果dequeue出這個值就跳出while迴圈，到join結束thread

```c
void Consumer::start() {
	// TODO: starts a Consumer thread
	pthread_create(&t, nullptr, Consumer::process, (void*)this);
}

int Consumer::cancel() {
	// TODO: cancels the consumer thread
	this->worker_queue->enqueue(nullptr);
	return 0;
}

void* Consumer::process(void* arg) {
	Consumer* consumer = (Consumer*)arg;

	pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, nullptr);

	while (!consumer->is_cancel) {
		pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, nullptr);

		// TODO: implements the Consumer's work
		Item* item = consumer->worker_queue->dequeue();
		if(item == nullptr){
			//consumer->worker_queue->enqueue(nullptr);
			break;
		}
		
		item->val = consumer->transformer->consumer_transform(item->opcode, item->val);
		
		consumer->output_queue->enqueue(item);

		pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, nullptr);
	}
```

### `consumer_controller.hpp`
- start(): create pthread
- cleanup(): 結束後main會呼叫cleanup，這裡會把還沒結束的consumer，通通cancel再join
- process(): 計算現在queue size，如果高於/低於threshold，就要調整consumer的thread數。分別呼叫consumer的construtor/deconstructor
```c
void ConsumerController::start() {
	// TODO: starts a ConsumerController thread
	pthread_create(&t, nullptr, ConsumerController::process, (void*)this);
}

void ConsumerController::cleanup() {
	for (Consumer* consumer : this->consumers) {
		// 呼叫consumer->cancel
		// 該函式不是呼叫pthread_cancel
		// 而是給worker queue傳入nullptr
		// 讓consumer自己停下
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
		if (queue_size > controller->high_threshold) {
			// 若大於high_threshold, 增加一個consumer的thread
			// 實作: 呼叫consumer constructor
		}else if (queue_size < controller->low_threshold && num_consumers > 1) {
			// 若小於low_threshold, 減少一個consumer的thread
			// 實作: 呼叫consumer deconstructor,
		}
		
		// Sleep for check_period microseconds
		usleep(controller->check_period);
	}
```
### `producer.hpp`
- start(): create pthread
- process(): 在while(true)迴圈裡，處理input_queue裡的元素，持續dequeue出來。如果拿到nullptr就可以結束迴圈
```c
void Producer::start() {
	// TODO: starts a Producer thread
	pthread_create(&t, nullptr, Producer::process, (void*)this);
}

void* Producer::process(void* arg) {
	// TODO: implements the Producer's work
	Producer* producer = (Producer*)arg;
	
	while (true) {
		// Take an item from input queue
		Item* item = producer->input_queue->dequeue();
		// Check for sentinel value (nullptr indicates end)
		
		if (item == nullptr) {
			// Put sentinel back for other producers
			producer->input_queue->enqueue(nullptr);
			break;
		}
		item->val = producer->transformer->producer_transform(item->opcode, item->val);
		producer->worker_queue->enqueue(item);
		//printf("[PRODUCER] enqueue++\n");
	}
	return nullptr;
}
```

### `writer.hpp`
- start: pthread create
- process: 用`while (writer->expected_lines--)`一行行處理，直到完成，就可以結束。因此writer不需要額外呼叫cancel，只要join即可
```c
void Writer::start() {
	// TODO: starts a Writer thread
	pthread_create(&t, nullptr, Writer::process, (void*)this);
}

void* Writer::process(void* arg) {
	// TODO: implements the Writer's work
	Writer* writer = (Writer*)arg;
	int count = 0;
	while (writer->expected_lines--) {
		// Take an item from output queue
		Item* item = writer->output_queue->dequeue();
		
		if (writer->ofs.is_open()) {
			// Write item to file
			writer->ofs << *item;
			writer->ofs.flush(); // Ensure data is written immediately
			count++;
		// Clean up the item
		delete item;
	}
	return nullptr;
}
```
### `main.cpp`
- 先依照執行順序把thread start，從reader開始往後，producer
- 在writer.join之後，就確定全部的東西都已做完，可以把thread關起來
    - 基於給定的資料行數n，reader讀進n行，writer也要寫n行才會結束
    - 所以writer.join()這個blocking call在main執行完後，就代表前面的producer, consumder都已執行完，可以安全地cancel, join
- cancel, join thread:
    - producer x4個
    - consumer_controller
- cancel, join consumer:
    - 透過consumer_controller.cleanup(), 間接把還活著的consumer結束


# Experiment
測資: 都使用01, size=4000
測試機器: mac air筆電, 10核
每100ms記錄三個queue的數量(理論上，但實際機器可能有誤差，因此圖的y軸還是僅作參考)

### baseline:
![image](https://hackmd.io/_uploads/HkhwcKBQWg.png)
上圖: consumer數量的變化

![image](https://hackmd.io/_uploads/rJssqYH7bl.png)
上三圖: (input_queue / worker_queue / output_queue)
其中:
- input_queue: 從頭到尾都是滿的
- worker_queue: 有波動，隨著consumer數量而變化
- output_queue: 一直都是200，遠小於上限的4000

可以推測: bottleneck在worker queue，也就是consumer的數量(因為producer的數量是固定的)


### 調整CONSUMER_CONTROLLER_CHECK_PERIOD的大小


![image](https://hackmd.io/_uploads/r1DW2FrXWe.png)

(上圖是4秒才檢查一次，慢4倍。consumer切換的頻率降低很多)
![image](https://hackmd.io/_uploads/HJAa2KH7bx.png)

(上圖是0.25秒檢查一次，快4倍，consumer切換的頻率高很多)

總結: 
- controller的頻率高度影響consumer調整的頻率，也使得worker_queue的變化速度(變快/變慢)
- worker_queue的波動會使得整體效能降低，但因為worker_queue的上限很低，相對來說波動很大。後續實驗試著提升work_queue size

### 調整CONSUMER_CONTROLLER_HIGH_THRESHOLD_PERCENTAGE


![image](https://hackmd.io/_uploads/B18l0YBm-e.png)
- 設定high_threshold = 50 -> 目標快速增加
- 設定low_threshold = 10 -> 避免降低consumer
結果: 還是有波動，推測是consumer增加的太快而導致


### 調整worker_queue size
#### size = 4000
![image](https://hackmd.io/_uploads/rkyJg5BQZx.png)
- 直接調整和output_queue一樣的4000，theshold採用預設
- 結果: consumer非常晚才開始增加

#### size = 4000 + consumer上限5個 + high_threshold = 10 (10%)
- 目標是讓consumer和producer的數量盡量平衡，因此設定consumer(5個)略多於producer(4個)
- 平衡後預期看到執行時間更短
![image](https://hackmd.io/_uploads/HkWC79BXZx.png)
分析: 
- worker_queue更平滑，最高值僅700，不會到上限4000
- 確實看到執行時間更短

### What happens if `WRITER_QUEUE_SIZE` is very small?
	
	A: 受限於 Disk I/O 寫入速度較慢，Output Queue 會迅速滿載。Consumers 隨即因無法寫入而 blocked，導致 Worker Queue 堆積並產生 Backpressure，進而迫使 Producers 因無法塞入任務而停擺，嚴重降低 system throughput。
	
### What happens if `READER_QUEUE_SIZE` is very small?
	
	A: Reader 頻繁觸發 queue capacity 而暫停，增加了 Context Switch Cost。同時，緩衝區過小導致 Producers 容易將資料瞬間耗盡，頻繁陷入 Starvation 的狀態。這種 Reader 與 Producer 交替 blocked 的現象讓系統沒辦法保持流暢運作，效能自然變得很差。

### Other Experiment

#### 1. 實驗環境規格與測資

* **Processor**: AMD Ryzen 9 5950X 16-Core Processor
* **Architecture**: x86_64, 32 Threads (16 Physical Cores)
* **Cache**: L3 Cache 64 MB
* **Clock Speed**: Base 3.4GHz
* **測資**: 使用01, size=4000

![producer_experiment_white](https://hackmd.io/_uploads/rkP0w9Bm-e.png)

#### 2. Producer Count 效能分析

* **Time Usage 與 Speedup (圖 1)**: 隨 Producer 增加，執行時間由 104.27s 降至 16.79s。1 至 4 個時加速最快，8 至 16 個時邊際效益開始遞減。
* **System Scaling (圖 2)**: Max Consumers 與 Producer 數量成正比。當 Producer 達 16 個時，Consumer 被擴展至 14 個且幾乎不縮減，system 時刻處於高負荷狀態。
* **Efficiency**: 隨執行緒增加，單一 Producer 貢獻度由 38.36 降至 14.89 Items/s，反映了 excessive concurrency 導致的 Context Switch 開銷。

#### 3. Discussion

**i. 4 個 Producers 是否為最佳配置？**
並非最佳。在 32 執行緒的硬體下，配置 4 個 Producer 會導致資源閒置。實驗證明說 **16 個 Producers** 配合動態擴充的 14 個 Consumers，能使總執行緒數達到 CPU 飽和點 (約 33 執行緒)，獲得最短執行時間。

**ii. Producer Count 過大 (ex: 16) 的影響**

* **Context Switch 開銷**: 執行緒總數逼近硬體上限，OS 頻繁切換任務導致處理效率下滑。
* **調節能力飽和**: Worker Queue 長期爆滿，使 Controller 無法觸發縮減機制，只能維持最大數量運作。

# Feedback, Difficulty
- 遇到程式無法結束的問題，最後是印出log來判斷執行到哪裡
- 原本用cancel來結束producer, consumer，但是發現在queue都空的時候，pthread會block在conditional wait那邊。一旦被cancel，卻奇妙地無法結束
- 查詢資料後，推測在`pthread_cond_wait(&cond_dequeue, &mutex);`被block的thread，在cancel之後，會重新拿回mutex並結束。而mutex被鎖住，就會造成deadlock
