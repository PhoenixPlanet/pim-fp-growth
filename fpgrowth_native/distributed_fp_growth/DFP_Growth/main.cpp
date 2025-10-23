#include "dfp_growth.h"
#include "db.h"
#include <iostream>
#include <vector>
#include <string>

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: " << argv[0] << " <data_file> <min_support>" << std::endl;
        return 1;
    }
    std::string db_path = argv[1];
    int min_support = std::stoi(argv[2]);
    DFP_Growth dfp(db_path, min_support);
    std::vector<std::vector<int>> frequent_itemsets = dfp.launch_fp_growth();
    std::vector<std::vector<int>> filtered_itemsets = dfp.filter_fp_growth(frequent_itemsets);
    std::cout << "Frequent Itemsets:" << std::endl;
    for (const auto& itemset : filtered_itemsets) {
        for (int item : itemset) {
            std::cout << item << " ";
        }
        std::cout << std::endl;
    }

    return 0;
}