# Contributing to HSNPS

First off, thank you for considering contributing to HSNPS! It's people like you that make open source such a great community.

## How to Contribute

1. **Fork the repository** to your own GitHub account.
2. **Clone the project** to your local machine.
3. **Create a branch** for your feature or bug fix: `git checkout -b feature/my-new-feature`
4. **Build and Test** your changes locally using CMake to ensure cross-platform compatibility isn't broken.
5. **Commit your changes**: Provide a clear, descriptive commit message.
6. **Push the branch**: `git push origin feature/my-new-feature`
7. **Open a Pull Request** against the main repository.

## Coding Guidelines
- Stick to standard **C++17** practices.
- Ensure your code doesn't implicitly break compilation on Linux (POSIX) vs Windows (MSVC/MinGW). Wrap strictly OS-specific logic in `#ifdef _WIN32` blocks.
- Comment complex or critical sections heavily utilizing standard Doxygen syntaxes.