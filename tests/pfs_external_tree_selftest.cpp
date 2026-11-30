#include "pfs_external_tree.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace themepkg::pfs;

static void expect(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

int main() {
    try {
        const PfsTree outer = build_outer_pfs_tree(123456);
        expect(outer.nodes.size() == 3, "outer tree must contain root, uroot and pfs_image.dat");
        expect(outer.nodes[0].type == TreeNodeType::Directory, "node 0 must be root");
        expect(outer.nodes[1].path == "uroot", "uroot path mismatch");
        expect(outer.nodes[1].type == TreeNodeType::Directory, "uroot must be directory");
        expect(outer.nodes[2].path == "uroot/pfs_image.dat", "PFSC path mismatch");
        expect(outer.nodes[2].type == TreeNodeType::File, "pfs_image.dat must be file");
        expect(outer.nodes[2].file_size == 123456, "PFSC size mismatch");
        expect(outer.flat_paths.size() == 2, "flat path count mismatch");
        expect(outer.flat_paths[0].path == "uroot", "flat paths must be sorted");
        expect(outer.flat_paths[1].path == "uroot/pfs_image.dat", "flat file path mismatch");
        const auto root_children = sorted_children(outer, 0);
        expect(root_children.size() == 1 && outer.nodes[root_children[0]].name == "uroot",
               "root child enumeration mismatch");
        const auto uroot_children = sorted_children(outer, 1);
        expect(uroot_children.size() == 1 && outer.nodes[uroot_children[0]].name == "pfs_image.dat",
               "uroot child enumeration mismatch");

        const PfsTree nested = build_pfs_tree({
            {"sce_sys/param.sfo", 1188},
            {"texture/background/homescreen.png", 9000},
            {"texture/background/functionscreen.png", 8000}
        });
        expect(nested.nodes.size() == 7, "nested tree node count mismatch");
        expect(nested.flat_paths.size() == 6, "nested flat path count mismatch");

        bool rejected_traversal = false;
        try { (void)build_pfs_tree({{"uroot/../escape", 1}}); }
        catch (const std::invalid_argument&) { rejected_traversal = true; }
        expect(rejected_traversal, "path traversal must be rejected");

        bool rejected_duplicate = false;
        try { (void)build_pfs_tree({{"a/file.bin", 1}, {"a/file.bin", 2}}); }
        catch (const std::invalid_argument&) { rejected_duplicate = true; }
        expect(rejected_duplicate, "duplicate paths must be rejected");

        bool rejected_collision = false;
        try { (void)build_pfs_tree({{"a", 1}, {"a/b", 2}}); }
        catch (const std::invalid_argument&) { rejected_collision = true; }
        expect(rejected_collision, "file/directory collision must be rejected");

        std::cout << "OK: outer /uroot/pfs_image.dat tree, inode assignment, parent links, sorted children, flat path list, traversal and collision validation\n";
        std::cout << "OUTER_NODE_COUNT=" << outer.nodes.size()
                  << " OUTER_FLAT_PATH_COUNT=" << outer.flat_paths.size()
                  << " PFSC_PAYLOAD_SIZE=" << outer.nodes[2].file_size << "\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "FAIL: " << ex.what() << "\n";
        return 1;
    }
}
