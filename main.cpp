#include <filesystem>
#include <iostream>
#include <vector>
#include <string>
#include <optional>

/*
    So there are two ideas:
        1. We recurse and draw immediately
        2. Have a bit of fun and use some design patterns to flesh this out and later make a gui or as a static lib

    We can think of this like a Leetcode program:
        - We are building up an N-ary tree with subStructures and names.
        - Recursively build, everytime we encounter a subdir, we can either push it bfs or do dfs style and recurse
        - build up the names and continue until we have a full tree structure.


*/

class UIStrategy
{
public:
    virtual ~UIStrategy() = default;
    virtual void Render( const std::vector< std::string >& vsLines ) = 0;
};

class CLI : public UIStrategy
{
public:

    void Render( const std::vector< std::string >& vsLines )
    {
        for( const auto& line : vsLines )
            std::cout << line << "\n";
    }

};

struct TreeDir
{
    bool                                    m_bIsDir;
    std::string                             m_sName;
    std::optional< std::vector< TreeDir > > m_vsFiles; // Child nodes - maybe split this into dirs and files? two vectors?
    size_t                                  m_szDepthFromRoot;
};

/*
class GUI : public UIStrategy - todo, setup opengl + imgui and get rendering going OR, see about making my own immediate mode ui... I already have a framework
*/

class TreeBuilder
{
public:
    // rule of 0 - everything here is trivial or has their operators/rule of x implemented

    /**
        Given a path, it should attempt build at it's level to a max depth - Maybe make this in the constructor?
        As soon as it's constructed it should build up the tree? Similar to RAII. 
        It would come out of a recursive solution much easier I think.
    */
    TreeDir Build( std::filesystem::path fsPath, size_t szMaxDepth )
    {
        auto builtTree = Recurse( fsPath, szMaxDepth );

        return builtTree.has_value() ? builtTree.value() : TreeDir{};
    }

private:

    /*
               dir
          /     |     \ 
         file   null?  dir
                       |  \
                      file
                      
        Nevermind, how could you have a nullptr when making the tree (B+ on most filesystems (in my case ext4)), 
            unless something is invalidated/deleted whilst creating the tree.

        Maybe need a OS level lock for multi-threading support or perhaps there is a smarter way.

        Otherwise this raises a good question that perhaps we don't need to care about nullptrs.
    */
    std::optional< TreeDir > Recurse( std::filesystem::path fsPath, size_t szDepthRemaining )
    {
        if ( fsPath.empty() || szDepthRemaining == 0 )
            return {};

        TreeDir node;
        node.m_sName = fsPath.filename().string();
        node.m_szDepthFromRoot = szDepthRemaining;

        if ( std::filesystem::is_directory( fsPath) ) // Check if directory, otherwise go back up
        {
            node.m_bIsDir = true;
            node.m_vsFiles.emplace(); // Force vector construction

            for( const auto& entry : std::filesystem::directory_iterator( fsPath ) )
            {
                auto child = Recurse( entry.path(), szDepthRemaining - 1 );
                if ( child.has_value() )
                    node.m_vsFiles->push_back( std::move( child.value() ) );
            }
        }
        else 
        {
            node.m_bIsDir = false;
            // no files -> std::nullopt - leaf node, no children
        }

        return node;
    }
};

class TreeFormatter
{

public: 

    std::vector< std::string > Format( const TreeDir& pRoot )
    {
        m_vsLines.clear();

        // Root is special, just its name, no connector
        m_vsLines.push_back( pRoot.m_sName );

        // Otherwise
        if ( pRoot.m_vsFiles.has_value() )
        {
            int iSize = pRoot.m_vsFiles->size();
            for( int i = 0; i < iSize; ++i )
            {
                FormatNode( pRoot.m_vsFiles->at( i ), "", i == iSize - 1);
            }
        }

        return m_vsLines;
    }

private:
    std::vector< std::string > m_vsLines;

    void FormatNode( 
        const TreeDir& pNode,
        const std::string& sPrefix,
        bool bIsLast 
    )
    {
        std::string sConnector = bIsLast ? "└──" : "├──";
        
        m_vsLines.push_back( sPrefix + sConnector + pNode.m_sName );
        
        /*
            This is the core idea:
                If *I* was the last child, my children see blank space where I was
                If *I* was NOT the last child, my children see a continuing │ line
        */
        if ( pNode.m_vsFiles.has_value() )
        {
            std::string sChildPrefix = sPrefix + ( bIsLast ? "   " : "│  " );

            int iSize = pNode.m_vsFiles->size();
            for ( int i = 0; i < iSize; ++i )
            {
                FormatNode( pNode.m_vsFiles->at( i ), sChildPrefix, i == iSize - 1 );
            }
        }

    }

};

class App
{
public:
    App( UIStrategy& ui ) : m_pUi{ ui } 
    {};

    void Run( const std::filesystem::path& fsPath, size_t szMaxDepth )
    {
        auto tree = m_builder.Build(fsPath, szMaxDepth );
        auto lines = m_formatter.Format( tree );
        m_pUi.Render( lines ); 
    } 

private:
    TreeFormatter m_formatter;
    TreeBuilder m_builder;
    UIStrategy& m_pUi;
};

/*

                v   writer
    [   1,  2,  3   ]
        ^
        r

        m_writer.acquire( memory_acquire ) 
        data[ m_writer++ ] = input;
        m_writer.publish(); 

        +----------+
        |           |
        |    queue     |
        |           |
        +----------+
        |           /
        /   queue  |
        |           |
        +----------+
        |           |
        |   locked  |
        |           |
        +----------+

    m_read.load()

    builder_t1          builder_t2      builder_t3
        |                   |               |

                    formatter

*/

int main( int argc, char* argv[] )
{
    CLI cli;

    App app( cli );

    std::filesystem::path target = ( argc > 1 )
        ? std::filesystem::path( argv[1] )
        : std::filesystem::current_path();

    size_t maxDepth = 10;

    app.Run( target, maxDepth );
}