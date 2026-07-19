#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#define DEFAULT_ORDER 4

typedef struct Node
{
	bool          is_leaf;
	int           num_keys;
	int*          keys;
	struct Node** children;
	void**        values;
	struct Node*  parent;
	struct Node*  next;
}
Node;

typedef struct BPlusTree
{
	Node* root;
	int   order;
}
BPlusTree;

void split_internal_node(Node *node, BPlusTree *tree);

// 创建新节点
Node *create_node(bool is_leaf, int order)
{
	Node *node = (Node *)malloc(sizeof(Node));
	node->is_leaf = is_leaf;
	node->num_keys = 0;
	node->keys = (int *)malloc((order - 1) * sizeof(int));
	node->parent = NULL;
	node->next = NULL;
	if (is_leaf)
	{
		node->values = (void **)malloc((order - 1) * sizeof(void *));
		node->children = NULL;
	}
	else
	{
		node->children = (Node **)malloc(order * sizeof(Node *));
		node->values = NULL;
	}
	return node;
}

// 初始化B+树
BPlusTree *create_bplus_tree(int order)
{
	BPlusTree *tree = (BPlusTree *)malloc(sizeof(BPlusTree));
	tree->root = NULL;
	tree->order = order;
	return tree;
}

// 查找键应插入的叶子节点
Node *find_leaf(Node *root, int key)
{
	if (!root) return NULL;
	Node *current = root;
	while (!current->is_leaf)
	{
		int i = 0;
		while (i < current->num_keys && key >= current->keys[i]) i++;
		current = current->children[i];
	}
	return current;
}

// 分裂叶子节点
void split_leaf_node(Node *leaf, BPlusTree *tree)
{
	Node *new_leaf = create_node(true, tree->order);
	int split_pos = (tree->order) / 2;
	new_leaf->num_keys = leaf->num_keys - split_pos;

	for (int i = 0; i < new_leaf->num_keys; i++)
	{
		new_leaf->keys[i] = leaf->keys[split_pos + i];
		new_leaf->values[i] = leaf->values[split_pos + i];
	}
	leaf->num_keys = split_pos;

	new_leaf->next = leaf->next;
	leaf->next = new_leaf;
	new_leaf->parent = leaf->parent;

	int promote_key = new_leaf->keys[0];
	Node *parent = leaf->parent;

	if (!parent)
	{
		parent = create_node(false, tree->order);
		parent->children[0] = leaf;
		tree->root = parent;
		leaf->parent = parent;
		new_leaf->parent = parent;
	}

	int insert_pos = 0;
	while (insert_pos < parent->num_keys && promote_key > parent->keys[insert_pos])
	{
		insert_pos++;
	}

	for (int i = parent->num_keys; i > insert_pos; i--)
	{
		parent->keys[i] = parent->keys[i - 1];
	}
	for (int i = parent->num_keys + 1; i > insert_pos + 1; i--)
	{
		parent->children[i] = parent->children[i - 1];
	}

	parent->keys[insert_pos] = promote_key;
	parent->children[insert_pos + 1] = new_leaf;
	parent->num_keys++;

	if (parent->num_keys == tree->order)
	{
		split_internal_node(parent, tree);
	}
}

// 分裂内部节点
void split_internal_node(Node *node, BPlusTree *tree)
{
	Node *new_node = create_node(false, tree->order);
	int split_pos = (tree->order - 1) / 2;
	int promote_key = node->keys[split_pos];
	new_node->num_keys = node->num_keys - split_pos - 1;

	for (int i = 0; i < new_node->num_keys; i++)
	{
		new_node->keys[i] = node->keys[split_pos + 1 + i];
	}
	for (int i = 0; i <= new_node->num_keys; i++)
	{
		new_node->children[i] = node->children[split_pos + 1 + i];
		new_node->children[i]->parent = new_node;
	}

	node->num_keys = split_pos;
	Node *parent = node->parent;

	if (!parent)
	{
		parent = create_node(false, tree->order);
		parent->children[0] = node;
		tree->root = parent;
		node->parent = parent;
		new_node->parent = parent;
	}

	int insert_pos = 0;
	while (insert_pos < parent->num_keys && promote_key > parent->keys[insert_pos])
	{
		insert_pos++;
	}

	for (int i = parent->num_keys; i > insert_pos; i--)
	{
		parent->keys[i] = parent->keys[i - 1];
	}
	for (int i = parent->num_keys + 1; i > insert_pos + 1; i--)
	{
		parent->children[i] = parent->children[i - 1];
	}

	parent->keys[insert_pos] = promote_key;
	parent->children[insert_pos + 1] = new_node;
	parent->num_keys++;

	if (parent->num_keys == tree->order)
	{
		split_internal_node(parent, tree);
	}
}

// 插入键值对
void insert(BPlusTree *tree, int key, void *value)
{
	if (!tree->root)
	{
		tree->root = create_node(true, tree->order);
		tree->root->keys[0] = key;
		tree->root->values[0] = value;
		tree->root->num_keys = 1;
		return;
	}

	Node *leaf = find_leaf(tree->root, key);
	int pos = 0;
	while (pos < leaf->num_keys && key > leaf->keys[pos])
	{
		pos++;
	}

	for (int i = leaf->num_keys; i > pos; i--)
	{
		leaf->keys[i] = leaf->keys[i - 1];
		leaf->values[i] = leaf->values[i - 1];
	}

	leaf->keys[pos] = key;
	leaf->values[pos] = value;
	leaf->num_keys++;

	if (leaf->num_keys == tree->order)
	{
		split_leaf_node(leaf, tree);
	}
}

// 查找键对应的值
void *search(Node *root, int key)
{
	Node *leaf = find_leaf(root, key);
	if (!leaf)
	{
		return NULL;
	}
	else
	{
		for (int i = 0; i < leaf->num_keys; i++)
		{
			if (leaf->keys[i] == key)
			{
				return leaf->values[i];
			}
			else
			{
				continue;
			}
		}
	}
	return NULL;
}

// 打印B+树（辅助函数）
void print_tree(Node *node, int level)
{
	if (!node)
	{
		return;
	}
	else
	{
		printf("Level %d: ", level);
		for (int i = 0; i < node->num_keys; i++)
		{
			printf("%d ", node->keys[i]);
		}
		printf("\n");
		if (!node->is_leaf)
		{
			for (int i = 0; i <= node->num_keys; i++)
			{
				print_tree(node->children[i], level + 1);
			}
		}
	}
}

int main()
{
	BPlusTree *tree = create_bplus_tree(DEFAULT_ORDER);

	// 示例插入
	for (int i = 1; i <= 10; i++)
	{
		insert(tree, i, (void*)(long long int)i);
	}

	printf("B+ Tree Structure:\n");
	print_tree(tree->root, 0);
	
	// 示例搜索
	int key = 5;
	void* result = search(tree->root, key);
	if (result)
	{
		printf("Key %i found with value %lli\n", key, (long long int)result);
	}
	else
	{
		printf("Key %i not found\n", key);
	}
	return 0;
}