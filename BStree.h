#pragma once

//  Фрагменты для реализации сбалансированных деревьев поиска - заготовка, не рабочая, доделать

#include <iostream>
#include <cassert>
#include <queue>
#include <vector>
#include <string>
#include <iterator>
#include <memory>
#include <memory_resource>
#include <initializer_list>
#include <functional>
#include <exception>
#include <algorithm>
#include <fstream>

template<typename T, class Compare = std::less<T>, class Allocator = std::allocator<T>>
class Binary_Search_Tree
{
	//  Объект для сравнения ключей. Должен удовлетворять требованию строго слабого порядка, т.е. иметь свойства:
	//    1. Для любого x => cmp(x,x) == false (антирефлексивность)
	//    2. Если cmp(x,y) == true  =>  cmp(y,x) == false (асимметричность)
	//    3. Если cmp(x,y) == cmp(y,z) == true  =>  cmp(x,z) == true  (транзитивность)
	//    4. Если cmp(x,y) == cmp(y,z) == false  =>  cmp(x,z) == false  (транзитивность несравнимости)
	//  Этим свойством обладает, к примеру, оператор <. Если нужно использовать оператор <= , который не обладает
	//     нужными свойствами, то можно использовать его отрицание и рассматривать дерево как инвертированное от требуемого.
	Compare cmp = Compare();

	//  Узел бинарного дерева, хранит ключ, три указателя и признак nil для обозначения фиктивной вершины
	class Node
	{
	public:  //  Все поля открыты (public), т.к. само определение узла спрятано в private-части дерева
		//  Возможно, добавить поле типа bool для определения того, является ли вершина фиктивной (листом)
		Node* parent;
		Node* left;
		Node* right;
		int height;
		//  Хранимый в узле ключ
		T data;
		Node(T value = T(), Node* p = nullptr, Node* l = nullptr, Node* r = nullptr) : parent(p), data(value), left(l), right(r),height(1) {}
	};

	//  Стандартные контейнеры позволяют указать пользовательский аллокатор, который используется для
	//  выделения и освобождения памяти под узлы (реализует замену операций new/delete). К сожалению, есть 
	//  типичная проблема – при создании дерева с ключами типа T параметром шаблона традиционно указывается
	//  std::allocator<T>, который умеет выделять память под T, а нам нужен аллокатор для выделения/освобождения
	//  памяти под Node, т.е. std::allocator<Node>. Поэтому параметр шаблона аллокатора нужно изменить
	//  с T на Node, что и делается ниже. А вообще это одна из самых малополезных возможностей - обычно мы
	//  пользовательские аллокаторы не пишем, это редкость.

	//  Определяем тип аллокатора для Node (Allocator для T нам не подходит)
	using AllocType = typename std::allocator_traits<Allocator>::template rebind_alloc < Node >;
	//  Аллокатор для выделения памяти под объекты Node
	AllocType Alc;
	
	//  Рекурсивное клонирование дерева (не включая фиктивную вершину)
	//  Идея так себе - вроде пользуемся стандартной вставкой, хотя явное клонирование вершин было бы лучше
	void clone(Node * from, Node * other_dummy)
	{
		if (from == other_dummy)
			return;
		//	клонирование через insert? оно же будет переразвешиваться
		// Это ещё и рекурсивный проход в ширину, выраждает дево в список
		insert(from->data);	
		clone(from->right, other_dummy);
		clone(from->left, other_dummy);
	}
public:
	//  Эти типы должен объявлять контейнер - для функциональности
	using key_type = T;
	using key_compare = Compare;
	using value_compare = Compare;
	using value_type = typename T;
	using allocator_type = typename AllocType;
	using size_type = typename size_t;
	using difference_type = typename size_t;
	using pointer = typename T *;
	using const_pointer = typename const pointer;
	using reference = value_type & ;
	using const_reference = const value_type &;
	//using iterator = typename _Mybase::iterator;   //  Не нужно! Явно определили iterator внутри данного класса
	class iterator;   //  Предварительное объявление класса iterator, т.к. он определён ниже
	using const_iterator = iterator;
	using reverse_iterator = std::reverse_iterator<iterator>;
	using const_reverse_iterator = std::reverse_iterator<const_iterator>;

private:
	// Указательно на фиктивную вершину
	Node* dummy;

	//  Количесто элементов в дереве
	size_type tree_size = 0;

	size_t rotation_count = 0;


	int get_height(Node* node) const noexcept {
		return node == dummy ? 0 : node->height;
	}

	void update_height(Node* node) noexcept {
		if (node == dummy) return;
		node->height = 1 + std::max(get_height(node->left), get_height(node->right));
	}

	int balance_factor(Node* node) const noexcept {
		return node == dummy ? 0 : get_height(node->left) - get_height(node->right);
	}

	Node* rotate_left(Node* x) {
		rotation_count++;
		Node* y = x->right;
		Node* T2 = y->left;

		// Выполнение поворота
		y->left = x;
		x->right = T2;

		// Обновление родителей
		y->parent = x->parent;
		x->parent = y;
		if (T2 != dummy) T2->parent = x;

		// Обновление высот
		update_height(x);
		update_height(y);

		return y; // Новый корень поддерева
	}

	Node* rotate_right(Node* y) {
		rotation_count++;
		Node* x = y->left;
		Node* T2 = x->right;

		// Выполнение поворота
		x->right = y;
		y->left = T2;

		// Обновление родителей
		x->parent = y->parent;
		y->parent = x;
		if (T2 != dummy) T2->parent = y;

		// Обновление высот
		update_height(y);
		update_height(x);

		return x; // Новый корень поддерева
	}

	//balance
	Node* balance(Node* node) {
		if (node == dummy) return node;

		update_height(node);
		int bf = balance_factor(node);

		// LL case
		if (bf > 1 && balance_factor(node->left) >= 0)
			return rotate_right(node);

		// LR case
		if (bf > 1 && balance_factor(node->left) < 0) {
			node->left = rotate_left(node->left);
			return rotate_right(node);
		}

		// RR case
		if (bf < -1 && balance_factor(node->right) <= 0)
			return rotate_left(node);

		// RL case
		if (bf < -1 && balance_factor(node->right) > 0) {
			node->right = rotate_right(node->right);
			return rotate_left(node);
		}

		return node;
	}

	void rebalance_after_erase(Node* start) {
		while (start && start != dummy) {
			Node* parent = start->parent;
			Node* balanced = balance(start);

			if (parent == dummy) {
				dummy->parent = balanced;
			}
			else if (parent->left == start) {
				parent->left = balanced;
			}
			else {
				parent->right = balanced;
			}

			if (balanced) balanced->parent = parent;
			start = parent;
		}
	}


	// Создание фиктивной вершины - используется только при создании дерева
	inline Node* make_dummy()
	{
		// Выделяем память по размеру узла без конструирования
		dummy = Alc.allocate(1);
		
		dummy->parent = dummy;

		dummy->left = dummy;

		dummy->right = dummy;
		dummy->height = 0;
		//  Возвращаем указатель на созданную вершину
		return dummy;
	}

	// Создание узла дерева 
	template <typename U>
	inline Node* make_node(U&& elem, Node* parent, Node* left, Node* right)
	{
		Node* new_node = Alc.allocate(1); // выделяем память под узел

		// Инициализируем указатели напрямую
		new_node->parent = parent;
		new_node->left = left;
		new_node->right = right;
		new_node->height = 1;

		// Конструируем только поле данных (например, std::string)
		std::allocator_traits<AllocType>::construct(Alc, &(new_node->data), std::forward<U>(elem));

		return new_node;
	}

	// Удаление фиктивной вершины
	inline void delete_dummy(Node* node) {
		if (!node) return;
		std::allocator_traits<AllocType>::deallocate(Alc, node, 1);
	}
	
	// Удаление вершины дерева
	inline void delete_node(Node* node)
	{
		if (!node || node == dummy) return;

		// Разрушаем только поле data
		std::allocator_traits<AllocType>::destroy(Alc, &(node->data));

		// Освобождаем память узла
		Alc.deallocate(node, 1);
	}

public:
	//  Класс итератора для дерева поиска
	class iterator 
	{
		friend class Binary_Search_Tree;
	protected:
		//  Указатель на узел дерева
		Node* data;
		//  Указатель на дерево-владельца, нужен для доступа к фиктивной вершине
		const Binary_Search_Tree* tree;

		explicit iterator(Node* d = nullptr, const Binary_Search_Tree* t = nullptr) : data(d), tree(t) { }
		
		//  Указатель на узел дерева
		inline Node* &_data()
		{
			return data;
		}

		inline const Binary_Search_Tree* _tree() const
		{
			return tree;
		}

		//  Родительский узел дерева
		inline iterator Parent() const noexcept
		{
			return iterator(data->parent, tree);
		}
		//  Левый дочерний узел (если отсутствует, то фиктивная вершина)
		inline iterator Left() const noexcept
		{
			return iterator(data->left, tree);
		}
		//  Правый дочерний узел (если отсутствует, то фиктивная вершина)
		inline iterator Right() const noexcept
		{
			return iterator(data->right, tree);
		}
		//  Является ли узел дерева левым у своего родителя
		inline bool IsLeft() const noexcept
		{
			return data->parent && data->parent->left == data;
		}
		//  Является ли узел дерева правым у своего родителя
		inline bool IsRight() const noexcept
		{
			return data->parent && data->parent->right == data;
		}
		//  Поиск «самого левого» элемента
		iterator GetMin() {
			if (!tree || !data) return *this;
			Node* cur = data;
			while (cur->left != tree->dummy)
				cur = cur->left;
			return iterator(cur, tree);
		}
		//  Поиск «самого правого» элемента
		iterator GetMax() {
			if (!tree || !data) return *this;
			Node* cur = data;
			while (cur->right != tree->dummy)
				cur = cur->right;
			return iterator(cur, tree);
		}
	public:
		//  Определяем стандартные типы в соответствии с требованиями стандарта к двунаправленным итераторам
		using iterator_category = std::bidirectional_iterator_tag;
		using value_type = Binary_Search_Tree::value_type;
		using difference_type = Binary_Search_Tree::difference_type;
		using pointer = const T*;
		using reference = const T&;

		//  Значение в узле, на который указывает итератор
		inline const T& operator*() const
		{
			return data->data;
		}

		//  Проверка на фиктивный элемент (аналог end())
		inline bool isNil() const noexcept
		{
			return !tree || !data || data == tree->dummy;
		}

		//  Преинкремент - следующий элемент множества
		iterator & operator++()
		{
			if (isNil()) return *this;

			Node* cur = data;
			//  Если есть правое поддерево – идём в него и затем до самого левого
			if (cur->right != tree->dummy)
			{
				cur = cur->right;
				while (cur->left != tree->dummy)
					cur = cur->left;
			}
			else
			{
				//  Идём вверх, пока текущий узел является правым сыном
				Node* parent = cur->parent;
				while (parent != tree->dummy && cur == parent->right)
				{
					cur = parent;
					parent = parent->parent;
				}
				cur = parent; // может стать фиктивной вершиной (end)
			}

			data = cur;
			return *this;
		}
		//  Предекремент - переход на предыдущий элемент множества
		iterator & operator--()
		{
			//  Если мы на end(), то предыдущий элемент – максимальный
			if (isNil())
			{
				if (!tree || tree->empty()) return *this;
				data = tree->dummy->right;
				return *this;
			}

			Node* cur = data;
			//  Если есть левое поддерево – идём в него и затем до самого правого
			if (cur->left != tree->dummy)
			{
				cur = cur->left;
				while (cur->right != tree->dummy)
					cur = cur->right;
			}
			else
			{
				//  Идём вверх, пока текущий узел является левым сыном
				Node* parent = cur->parent;
				while (parent != tree->dummy && cur == parent->left)
				{
					cur = parent;
					parent = parent->parent;
				}
				cur = parent;
			}

			data = cur;
			return *this;
		}
		//  Постинкремент
		iterator operator++(int) {
			iterator tmp(*this);
			++(*this);
			return tmp;
		}
		//  Постдекремент
		iterator operator--(int) {
			iterator tmp(*this);
			--(*this);
			return tmp;
		}

		friend bool operator != (const iterator & it_1, const iterator & it_2)
		{
			return it_1.data != it_2.data;
		}

		friend bool operator == (const iterator & it_1, const iterator & it_2)
		{
			return it_1.data == it_2.data;
		}
		
		//  Эти операции не допускаются между прямыми и обратными итераторами
		const iterator & operator=(const reverse_iterator& it) = delete;
		bool operator==(const reverse_iterator& it) = delete;
		bool operator!=(const reverse_iterator& it) = delete;
		iterator(const reverse_iterator& it) = delete;
	};
	
	iterator begin() const noexcept { return iterator(dummy->left, this); }
	iterator end() const noexcept { return iterator(dummy, this); }

	reverse_iterator rbegin() const	noexcept { return reverse_iterator(end()); }
	reverse_iterator rend() const noexcept { return reverse_iterator(begin()); }

	Binary_Search_Tree(Compare comparator = Compare(), AllocType alloc = AllocType())
		: dummy(make_dummy()), cmp(comparator), Alc(alloc) {}

	Binary_Search_Tree(std::initializer_list<T> il) : dummy(make_dummy())
	{
		for (const auto &x : il)
			insert(x);
	}

	AllocType get_allocator() const noexcept { return Alc; }
	key_compare key_comp() const noexcept { return cmp; }
	value_compare value_comp() const noexcept { return cmp; }

	inline bool empty() const noexcept { return tree_size == 0; }

public:
	template <class InputIterator>
	Binary_Search_Tree(InputIterator first, InputIterator last, Compare comparator = Compare(), AllocType alloc = AllocType()) : dummy(make_dummy()), cmp(comparator), Alc(alloc)
	{
		//  Вставляем элементы по одному, порядок неважен для корректности set
		std::for_each(first, last, [this](const T& x) { insert(x); });
	}

	Binary_Search_Tree(const Binary_Search_Tree & tree) : dummy(make_dummy())
	{	//  Размер задаём
		tree_size = tree.tree_size;
		if (tree.empty()) return;

		dummy->parent = recur_copy_tree(tree.dummy->parent, tree.dummy);
		dummy->parent->parent = dummy;

		//  Осталось установить min и max
		dummy->left = iterator(dummy->parent, this).GetMin()._data();
		dummy->right = iterator(dummy->parent, this).GetMax()._data();
	}

	private:

    //  Рекурсивное копирование дерева
	Node* recur_copy_tree(Node * source, const Node * source_dummy) 
	{
		//  Сначала создаём дочерние поддеревья
		Node* left_sub_tree;
		if (source->left != source_dummy)
			left_sub_tree = recur_copy_tree(source->left, source_dummy);
		else
			left_sub_tree = dummy;

		Node* right_sub_tree;
		if (source->right != source_dummy)
			right_sub_tree = recur_copy_tree(source->right, source_dummy);
		else
			right_sub_tree = dummy;
		
		//  Теперь создаём собственный узел
		Node* current = make_node(source->data, nullptr, left_sub_tree, right_sub_tree);
		//  Устанавливаем родителей
		if (source->right != source_dummy)
			current->right->parent = current;
		if (source->left != source_dummy)
			current->left->parent = current;
		//  Ну и всё, можно возвращать
		current->height = source->height; // Скопировать высоту

		return current;
	}

	public:

	void reset_rotation_count() { rotation_count = 0; }
	size_t get_rotation_count() const { return rotation_count; }
	const Binary_Search_Tree & operator=(const Binary_Search_Tree &tree)
	{
		if (this == &tree) return *this;
		
		Binary_Search_Tree tmp{tree};
		swap(tmp);
		
		return *this;
	}

	size_type size() const { return tree_size; }

	// Обмен содержимым двух контейнеров
	void swap(Binary_Search_Tree & other) noexcept {
		std::swap(dummy, other.dummy);

		//  Обмен размера множеств
		std::swap(tree_size, other.tree_size);
	}

	//  Вставка элемента по значению. 
	std::pair<iterator, bool> insert(const T & value)
	{
		return insert(T(value));
	}	

	std::pair<iterator, bool> insert(T&& value) {
		bool inserted = false;
		Node* inserted_node = nullptr;
		dummy->parent = insert_node(std::move(value), dummy->parent, dummy, inserted, &inserted_node);

		if (inserted) {
			++tree_size;
			update_min_max();
			return { iterator(inserted_node, this), true };  // Возвращаем вставленный узел!
		}
		else {
			return { find(value), false };
		}
	}

	//Принт боком

	void print_sideways() const {
		print_sideways(dummy->parent, 0);
	}

	private:
		void print_sideways(Node* node, int indent) const {
			if (node == dummy) return;
			print_sideways(node->right, indent + 4);
			if (indent) std::cout << std::string(indent, ' ');
			std::cout << node->data << "\n";
			print_sideways(node->left, indent + 4);
		}

		Node* insert_node(T&& value, Node* node, Node* parent, bool& inserted, Node** inserted_node) {
			if (node == dummy) {
				inserted = true;
				*inserted_node = make_node(std::move(value), parent, dummy, dummy);
				return *inserted_node;
			}

			if (cmp(value, node->data)) {
				node->left = insert_node(std::move(value), node->left, node, inserted, inserted_node);
				node->left->parent = node;
			}
			else if (cmp(node->data, value)) {
				node->right = insert_node(std::move(value), node->right, node, inserted, inserted_node);
				node->right->parent = node;
			}
			else {
				inserted = false;
				return node;
			}

			update_height(node);
			Node* balanced = balance(node);

			// Обновляем родителя после балансировки
			if (balanced->parent == nullptr) balanced->parent = parent;
			return balanced;
		}

		void update_min_max() {
			if (empty()) {
				dummy->left = dummy->right = dummy;
			}
			else {
				Node* root = dummy->parent;
				Node* min_node = root;
				while (min_node->left != dummy)
					min_node = min_node->left;
				Node* max_node = root;
				while (max_node->right != dummy)
					max_node = max_node->right;
				dummy->left = min_node;
				dummy->right = max_node;
			}
		}
public:
	iterator insert(const_iterator position, const value_type& x) {
		//  Проверяем, корректно ли задана позиция для вставки: ... prev -> x -> position -> ...
		//  2 5 6 7 10 11 15,    x = 8
		//  Для упрощения игнорируем позицию и используем обычную вставку
		(void)position;
		return insert(x).first;
		//  Всё???
	}

	//  Не самый лучший вариант.
	template <class InputIterator>
	void insert(InputIterator first, InputIterator last) {
		while (first != last) insert(*first++);
	}

	iterator find(const value_type& value) const {
		
		iterator current(dummy->parent, this);

		while (!current.isNil()) {
			if (cmp(value, *current))
				current = current.Left();
			else if (cmp(*current, value))
				current = current.Right();
			else
				return current;
		}

		return end();
	}

	iterator lower_bound(const value_type& key) {
		iterator current(dummy->parent, this), result(dummy, this);

		while (!current.isNil()) {
			if (!cmp(current.data->data, key)) {
				// current >= key
				result = current;
				current = current.Left();
			}
			else {
				current = current.Right();
			}
		}
		return result;
	}


	const_iterator lower_bound(const value_type& key) const {
		return const_iterator(const_cast<Binary_Search_Tree *>(this)->lower_bound(key));
	}

	iterator upper_bound(const value_type& key) {

		iterator current(dummy->parent, this), result(dummy, this);

		while (!current.isNil()) {
			if (cmp(key, current.data->data)) {
				// current > key
				result = current;
				current = current.Left();
			}
			else {
				current = current.Right();
			}
		}
		return result;
	}

	const_iterator upper_bound(const value_type& key) const {
		return const_iterator(const_cast<Binary_Search_Tree*>(this)->upper_bound(key));
	}

	size_type count(const value_type& key) const {
		return find(key) != end() ? 1 : 0;
	}

	std::pair<const_iterator, const_iterator> equal_range(const value_type& key) const {
		const_iterator lb = lower_bound(key);
		const_iterator ub = upper_bound(key);
		return std::make_pair(lb, ub);
	}

protected:
	//  Удаление листа дерева. Возвращает количество удалённых элементов
	size_type delete_leaf(iterator leaf) {
		#ifdef _DEBUG
		if (leaf.isNil()) return 0; // Стоит потом убрать, так как уже проверяем, что итератор валидный в erase
		#endif
		Node* node = leaf.data;
		Node* parent = node->parent;

		if (parent->left == node)
			parent->left = dummy;
		else if (parent->right == node)
			parent->right = dummy;

		delete_node(node);
		--tree_size;

		// Обновляем min/max
		if (empty())
			dummy->parent = dummy->left = dummy->right = dummy;
		else {
			iterator root_it(dummy->parent, this);
			dummy->left = root_it.GetMin()._data();
			dummy->right = root_it.GetMax()._data();
		}

		return 1;
	}

	//  Меняет местами текущий узел и максимальный в левом поддеревею Возвращает тот же итератор, но теперь он без правого поддерева
	iterator replace_with_max_left(iterator node) {
		iterator left_max = node.Left().GetMax();
		std::swap(node.data->data, left_max.data->data);
		return left_max;
	}


public:
	//Сохранение
	void save_to_file(const std::string& filename) const {
		std::ofstream out(filename);
		if (!out) {
			throw std::runtime_error("Cannot open file for writing");
		}

		// Лямбда для рекурсивного обхода in-order
		std::function<void(Node*)> inorder = [&](Node* node) {
			if (node == dummy) return;
			inorder(node->left);
			out << node->data << "\n";
			inorder(node->right);
			};

		inorder(dummy->parent);
	}

	// Загружает дерево из файла
	void load_from_file(const std::string& filename) {
		std::ifstream in(filename);
		if (!in) {
			throw std::runtime_error("Cannot open file for reading");
		}

		clear(); // очищаем текущее дерево

		T value;
		while (in >> value) {
			insert(value);
		}
	}
	//  Удаление элемента, заданного итератором. Возвращает количество удалённых элементов (для set - 0/1)
	iterator erase(iterator elem) {
		if (elem.isNil()) return elem;
		iterator next = elem;
		++next;

		Node* node = elem.data;
		Node* parent = node->parent; // сохраняем родителя заранее
		if (tree_size == 1) {
			delete_node(node);
			dummy->parent = dummy;
			dummy->left = dummy;
			dummy->right = dummy;
			tree_size = 0;
			return end();
		}
		// --- Случай 1: лист
		if (node->left == dummy && node->right == dummy) {
			if (parent->left == node) parent->left = dummy;
			else if (parent->right == node) parent->right = dummy;

			delete_node(node);
			--tree_size;

			rebalance_after_erase(parent);
			update_min_max();
			
			return next;
		}

		// --- Случай 2: один потомок
		if (node->left == dummy || node->right == dummy) {
			Node* child = (node->left != dummy) ? node->left : node->right;

			if (parent == dummy) {
				dummy->parent = child;
				child->parent = dummy;
			}
			else {
				if (parent->left == node)
					parent->left = child;
				else
					parent->right = child;
				child->parent = parent;
			}
		
			delete_node(node);
			--tree_size;

			rebalance_after_erase(parent);
			update_min_max();
			
			return next;
		}

		// --- Случай 3: два потомка
		// Заменяем узел на максимальный в левом поддереве
		iterator left_max = replace_with_max_left(elem);
		// Удаляем левый максимум (лист или один потомок)
		erase(left_max);
		return next;
	}
	
	size_type erase(const value_type& elem) {
		iterator it = find(std::move(elem));
		if (it.isNil())
			return 0;
		erase(it);
		return 1;
	}


	
	//  Проверить!!!
	iterator erase(const_iterator first, const_iterator last) {
		while (first != last)
			first = erase(first);
		return last;
	}

	//Если передавать по ссылкам,все хорошо. Конструктор копий принескольких деревьях ломается.
	friend bool operator== (const Binary_Search_Tree<T> &tree_1, const Binary_Search_Tree<T> & tree_2)
	{
		auto i = tree_1.begin(), ii = tree_2.begin();
		for (; (i != tree_1.end()) && (ii != tree_2.end()); ++i, ++ii)
		{
			if (*i != *ii)
				return false;
		}
		return i == tree_1.end() && ii == tree_2.end();
	}

	//  Очистка дерева (без удаления фиктивной вершины)
	void clear() {
		if (!dummy || dummy->parent == nullptr) {
			dummy->parent = dummy;
			dummy->left = dummy;
			dummy->right = dummy;
			tree_size = 0;
			return;
		}

		Free_nodes(dummy->parent);

		dummy->parent = dummy;
		dummy->left = dummy;
		dummy->right = dummy;
		tree_size = 0;
	}

private:
	//  Рекурсивное удаление узлов дерева, не включая фиктивную вершину
	void Free_nodes(Node* node) {
    if (!node || node == dummy) return;

    // Рекурсивно удаляем поддеревья
    if (node->left != dummy) Free_nodes(node->left);
    if (node->right != dummy) Free_nodes(node->right);

    // Удаляем текущий узел
    delete_node(node);
    }
	
public:
	~Binary_Search_Tree()
	{
		clear(); // рекурсивный деструктор
		delete_dummy(dummy);
	}
};

template <class Key, class Compare, class Allocator>
void swap(Binary_Search_Tree<Key, Compare, Allocator>& x, Binary_Search_Tree<Key, Compare, Allocator>& y) noexcept(noexcept(x.swap(y))) {
	x.swap(y);
};


template <class Key, class Compare, class Allocator>
bool operator==(const Binary_Search_Tree<Key, Compare, Allocator>& x, const Binary_Search_Tree<Key, Compare, Allocator>& y) {
	typename Binary_Search_Tree<Key, Compare, Allocator>::const_iterator it1{ x.begin() }, it2{ y.begin() };
	while (it1 != x.end() && it2 != y.end() && *it1 == *it2) {
		++it1; ++it2;
	}

	return it1 == x.end() && it2 == y.end();
}

template <class Key, class Compare, class Allocator>
bool operator<(const Binary_Search_Tree<Key, Compare, Allocator>& x, const Binary_Search_Tree<Key, Compare, Allocator>& y) {
	
	typename Binary_Search_Tree<Key, Compare, Allocator>::const_iterator it1{ x.begin() }, it2{ y.begin() };
	while (it1 != x.end() && it2 != y.end() && *it1 == *it2) {
		++it1; ++it2;
	}

	if (it1 == x.end())
		return it2 != y.end();
	
	return it2 != y.end() && *it1 < *it2;
}

template <class Key, class Compare, class Allocator>
bool operator!=(const Binary_Search_Tree<Key, Compare, Allocator>& x, const Binary_Search_Tree<Key, Compare, Allocator>& y) {
	return !(x == y);
}

template <class Key, class Compare, class Allocator>
bool operator>(const Binary_Search_Tree<Key, Compare, Allocator>& x, const Binary_Search_Tree<Key, Compare, Allocator>& y) {
	return y < x;
}

template <class Key, class Compare, class Allocator>
bool operator>=(const Binary_Search_Tree<Key, Compare, Allocator>& x, const Binary_Search_Tree<Key, Compare, Allocator>& y) {
	return !(x<y);
}

template <class Key, class Compare, class Allocator>
bool operator<=(const Binary_Search_Tree<Key, Compare, Allocator>& x, const Binary_Search_Tree<Key, Compare, Allocator>& y) {
	return   !(y < x);
}
